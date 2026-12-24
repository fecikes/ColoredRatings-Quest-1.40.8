#include "settings.hpp"

#include <algorithm>
#include <exception>
#include <string>

#include "config.hpp"
#include "main.hpp"

#include "bsml/shared/BSML-Lite.hpp"
#include "bsml/shared/BSML.hpp"

#include "beatsaber-hook/shared/utils/typedefs.h"

#include "HMUI/ViewController.hpp"
#include "UnityEngine/Color.hpp"
#include "UnityEngine/Object.hpp"
#include "UnityEngine/GameObject.hpp"
#include "UnityEngine/Transform.hpp"
#include "UnityEngine/RectTransform.hpp"
#include "UnityEngine/TextAnchor.hpp"
#include "UnityEngine/Vector2.hpp"
#include "UnityEngine/UI/Button.hpp"
#include "UnityEngine/UI/ContentSizeFitter.hpp"
#include "UnityEngine/UI/HorizontalLayoutGroup.hpp"
#include "UnityEngine/UI/LayoutElement.hpp"
#include "HMUI/CurvedTextMeshPro.hpp"
#include "HMUI/InputFieldView.hpp"

namespace CR {

namespace {

UnityEngine::Color ToColor(const Rgb& c) { return UnityEngine::Color{c.r, c.g, c.b, 1.0f}; }
Rgb ToRgb(const UnityEngine::Color& c) { return Rgb{c.r, c.g, c.b}; }

constexpr float kHeaderHeight = 7.0f;
constexpr float kRowHeight = 9.0f;
constexpr float kFieldHeight = 8.0f;

// Sima UnityW globálisban nem GC root: a mutató elavulhat, ezért SafePtrUnity
SafePtrUnity<UnityEngine::GameObject> g_container;
std::string g_status;  // az utolsó preset-művelet visszajelzése

void Fill();

// A görgető tartalma a gyerekek RectTransform magasságával számol (childControlHeight = false),
// a CreateText viszont 0 magasat ad, ezért kézzel kell beállítani, különben átfed a következővel.
void AddText(const BSML::Lite::TransformWrapper& parent, const std::string& text, float fontSize, float height) {
  auto* label = BSML::Lite::CreateText(parent, text, fontSize);
  UnityW<UnityEngine::RectTransform> rect = label->get_rectTransform();
  rect->set_sizeDelta(UnityEngine::Vector2{0.0f, height});
  auto* element = label->get_gameObject()->GetComponent<UnityEngine::UI::LayoutElement*>();
  if (!element) element = label->get_gameObject()->AddComponent<UnityEngine::UI::LayoutElement*>();
  element->set_minHeight(height);
  element->set_preferredHeight(height);
}

void AddHeader(const BSML::Lite::TransformWrapper& parent, const std::string& text) {
  AddText(parent, text, 4.0f, kHeaderHeight);
}

// Egy sor gombokkal, fix magassággal (ugyanazért, mint a szövegeknél)
UnityEngine::UI::HorizontalLayoutGroup* AddRow(const BSML::Lite::TransformWrapper& parent) {
  auto* row = BSML::Lite::CreateHorizontalLayoutGroup(parent);
  auto* fitter = row->get_gameObject()->GetComponent<UnityEngine::UI::ContentSizeFitter*>();
  if (fitter) fitter->set_verticalFit(UnityEngine::UI::ContentSizeFitter::FitMode::Unconstrained);
  row->set_spacing(3.0f);
  row->set_childForceExpandWidth(false);
  row->set_childForceExpandHeight(false);
  row->set_childAlignment(UnityEngine::TextAnchor::MiddleCenter);
  UnityW<UnityEngine::RectTransform> rect = row->get_rectTransform();
  rect->set_sizeDelta(UnityEngine::Vector2{0.0f, kRowHeight});
  return row;
}

// Presetváltáskor és a tier-ek számának változásakor a tartalmat újraépítjük. Csak a gyerekeket
// cseréljük, a görgető (és a görgetés helye) megmarad. A Destroy a frame végén történik, ezért
// addig ki is kapcsoljuk őket, hogy ne számítsanak bele az elrendezésbe.
void Rebuild() {
  if (!g_container) return;
  auto transform = g_container->get_transform();
  for (int i = transform->get_childCount() - 1; i >= 0; --i) {
    auto child = transform->GetChild(i)->get_gameObject();
    child->SetActive(false);
    UnityEngine::Object::Destroy(child.ptr());
  }
  Fill();
}

void LoadBuiltIn(const Config& preset, const std::string& name) {
  CopyColors(preset, GetConfig());
  SaveConfig();
  g_status = "Loaded: " + name;
  Rebuild();
}

// Egy mentőhely: névmező (a játék billentyűzetével), alatta Load / Save gomb
void AddSlot(const BSML::Lite::TransformWrapper& parent, int slot) {
  const Config& cfg = GetConfig();
  const std::string label = SlotLabel(cfg, slot);

  auto* row = AddRow(parent);
  auto* load = BSML::Lite::CreateUIButton(row->get_transform(), "Load " + label, "PracticeButton", [slot]() {
    const std::string name = SlotLabel(GetConfig(), slot);
    g_status = LoadSlot(slot) ? "Loaded: " + name : "Could not load " + name;
    Rebuild();
  });
  load->set_interactable(SlotExists(slot));
  auto* save = BSML::Lite::CreateUIButton(row->get_transform(), "Save " + label, "PracticeButton", [slot]() {
    const std::string name = SlotLabel(GetConfig(), slot);
    g_status = SaveSlot(slot) ? "Saved to " + name : "Could not save " + name;
    Rebuild();
  });

  // Gépelés közben nem építünk újra (bezárná a billentyűzetet), csak a gombfeliratokat frissítjük
  auto* field = BSML::Lite::CreateStringSetting(
      parent, "Slot " + std::to_string(slot) + " name (tap to rename)",
      cfg.slotNames[static_cast<size_t>(slot - 1)], [slot, load, save](StringW value) {
        try {
          const std::string text = value ? static_cast<std::string>(value) : std::string();
          GetConfig().slotNames[static_cast<size_t>(slot - 1)] = CleanSlotName(text);
          SaveConfig();
          const std::string name = SlotLabel(GetConfig(), slot);
          BSML::Lite::SetButtonText(load, "Load " + name);
          BSML::Lite::SetButtonText(save, "Save " + name);
        } catch (const std::exception& e) {
          ERROR("Rename failed: {}", e.what());
        } catch (...) {
          ERROR("Rename failed: unknown exception");
        }
      });
  field->_textLengthLimit = kMaxSlotName;
  auto rect = field->get_transform().cast<UnityEngine::RectTransform>();
  rect->set_sizeDelta(UnityEngine::Vector2{90.0f, kFieldHeight});
  // A névmező kerüljön a saját gombjai fölé
  field->get_transform()->SetSiblingIndex(row->get_transform()->GetSiblingIndex());
}

void AddPresets(const BSML::Lite::TransformWrapper& parent) {
  AddHeader(parent, "Color presets (rank + percentage)");

  auto* builtIn = AddRow(parent);
  BSML::Lite::CreateUIButton(builtIn->get_transform(), "Load Default", "PracticeButton",
                             []() { LoadBuiltIn(Config(), "Default"); });
  BSML::Lite::CreateUIButton(builtIn->get_transform(), "Load Default 2", "PracticeButton",
                             []() { LoadBuiltIn(Default2Preset(), "Default 2"); });

  for (int slot = 1; slot <= kSlotCount; ++slot) AddSlot(parent, slot);

  AddText(parent, g_status.empty() ? "Loading replaces your current colors" : g_status, 3.5f, 6.0f);
}

void Fill() {
  if (!g_container) return;
  try {
    auto parent = g_container->get_transform();
    Config& cfg = GetConfig();

    BSML::Lite::CreateToggle(parent, "Enabled", cfg.enabled, [](bool v) {
      GetConfig().enabled = v;
      SaveConfig();
    });
    BSML::Lite::CreateToggle(parent, "Colored rank (in song)", cfg.colorRank, [](bool v) {
      GetConfig().colorRank = v;
      SaveConfig();
    });
    BSML::Lite::CreateToggle(parent, "Colored rank (results screen)", cfg.colorResultsRank, [](bool v) {
      GetConfig().colorResultsRank = v;
      SaveConfig();
    });
    BSML::Lite::CreateToggle(parent, "Colored percentage (in song)", cfg.colorPercent, [](bool v) {
      GetConfig().colorPercent = v;
      SaveConfig();
    });
    BSML::Lite::CreateToggle(parent, "Smooth percentage colors", cfg.smoothPercent, [](bool v) {
      GetConfig().smoothPercent = v;
      SaveConfig();
    });

    AddPresets(parent);

    // Százalék színek: küszöb + szín, tetszőleges számban
    AddHeader(parent, "Percentage colors (highest reached threshold wins)");
    if (static_cast<int>(cfg.tiers.size()) < kMaxTiers) {
      BSML::Lite::CreateUIButton(parent, "Add tier", "PracticeButton", []() {
        auto& tiers = GetConfig().tiers;
        PercentTier t = tiers.empty() ? PercentTier{} : tiers.back();
        // Az új tier a legalacsonyabb küszöb alá kerül
        float lowest = 100.0f;
        for (const auto& x : tiers) lowest = std::min(lowest, x.threshold);
        t.threshold = std::max(0.0f, lowest - 5.0f);
        tiers.push_back(t);
        SaveConfig();
        Rebuild();
      });
    }
    if (static_cast<int>(cfg.tiers.size()) > kMinTiers) {
      BSML::Lite::CreateUIButton(parent, "Remove last tier", "PracticeButton", []() {
        auto& tiers = GetConfig().tiers;
        if (static_cast<int>(tiers.size()) > kMinTiers) tiers.pop_back();
        SaveConfig();
        Rebuild();
      });
    }
    for (int i = 0; i < static_cast<int>(cfg.tiers.size()); ++i) {
      const auto idx = static_cast<size_t>(i);
      BSML::Lite::CreateSliderSetting(parent, "Tier " + std::to_string(i + 1) + " threshold (%)", 1.0f,
                                      cfg.tiers[idx].threshold, 0.0f, 100.0f, [idx](float v) {
                                        auto& tiers = GetConfig().tiers;
                                        if (idx < tiers.size()) tiers[idx].threshold = v;
                                        SaveConfig();
                                      });
      BSML::Lite::CreateColorPicker(parent, "Tier " + std::to_string(i + 1) + " color", ToColor(cfg.tiers[idx].color),
                                    [idx](UnityEngine::Color c) {
                                      auto& tiers = GetConfig().tiers;
                                      if (idx < tiers.size()) tiers[idx].color = ToRgb(c);
                                      SaveConfig();
                                    });
    }
    BSML::Lite::CreateColorPicker(parent, "Below all tiers", ToColor(cfg.percentBase), [](UnityEngine::Color c) {
      GetConfig().percentBase = ToRgb(c);
      SaveConfig();
    });

    // Rank színek (SSS-től E-ig)
    AddHeader(parent, "Rank colors");
    for (int i = kRankCount - 1; i >= 0; --i) {
      BSML::Lite::CreateColorPicker(
          parent, std::string("Rank ") + kRankNames[static_cast<size_t>(i)], ToColor(cfg.rankColors[static_cast<size_t>(i)]),
          [i](UnityEngine::Color c) {
            GetConfig().rankColors[static_cast<size_t>(i)] = ToRgb(c);
            SaveConfig();
          });
    }

  } catch (const std::exception& e) {
    ERROR("Failed to build the settings menu: {}", e.what());
  } catch (...) {
    ERROR("Failed to build the settings menu: unknown exception");
  }
}

void ViewDidActivate(HMUI::ViewController* vc, bool firstActivation, bool, bool) {
  if (!firstActivation) return;
  try {
    g_container = BSML::Lite::CreateScrollableSettingsContainer(vc->get_transform());
    g_status.clear();
    Fill();
  } catch (const std::exception& e) {
    ERROR("Failed to open the settings menu: {}", e.what());
  } catch (...) {
    ERROR("Failed to open the settings menu: unknown exception");
  }
}

}  // namespace

void RegisterSettingsMenu() {
  if (!BSML::Register::RegisterSettingsMenu("ColoredRatings", ViewDidActivate, false)) {
    WARNING("Could not register the settings menu");
  }
}

}  // namespace CR
