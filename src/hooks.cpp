#include "hooks.hpp"

#include <exception>

#include "config.hpp"
#include "main.hpp"

#include "GlobalNamespace/ImmediateRankUIPanel.hpp"
#include "GlobalNamespace/LevelCompletionResults.hpp"
#include "GlobalNamespace/RankModel.hpp"
#include "GlobalNamespace/RelativeScoreAndImmediateRankCounter.hpp"
#include "GlobalNamespace/ResultsViewController.hpp"
#include "TMPro/TextMeshProUGUI.hpp"
#include "UnityEngine/Color.hpp"

using namespace GlobalNamespace;

namespace {

UnityEngine::Color ToColor(const CR::Rgb& c) { return UnityEngine::Color{c.r, c.g, c.b, 1.0f}; }

// Az eredeti szín alfáját megtartjuk (a játék néha halványítja a szöveget)
void Tint(TMPro::TextMeshProUGUI* text, const CR::Rgb& rgb) {
  if (!text) return;
  UnityEngine::Color color = text->get_color();
  color.r = rgb.r;
  color.g = rgb.g;
  color.b = rgb.b;
  text->set_color(color);
}

// Az eredményképernyő szövege újrahasznosul a pályák között, ezért az eredeti színét megjegyezzük,
// és visszaállítjuk, ha egy pályánál nem színezünk (bukás, kikapcsolt opció), különben megmaradna
// az előző pálya színe.
bool g_haveResultsDefault = false;
UnityEngine::Color g_resultsDefault{1.0f, 1.0f, 1.0f, 1.0f};
bool g_resultsTinted = false;

void RestoreResultsColor(TMPro::TextMeshProUGUI* text) {
  if (!text || !g_resultsTinted || !g_haveResultsDefault) return;
  text->set_color(g_resultsDefault);
  g_resultsTinted = false;
}

}  // namespace

// --- Pálya közbeni rank + százalék ---------------------------------------------
// A játék ezt hívja minden pontszám/rank változáskor, és itt írja ki a szövegeket.
MAKE_HOOK_MATCH(ImmediateRankUIPanel_RefreshUI, &ImmediateRankUIPanel::RefreshUI, void,
                ImmediateRankUIPanel* self) {
  ImmediateRankUIPanel_RefreshUI(self);
  try {
    const CR::Config& cfg = CR::GetConfig();
    if (!cfg.enabled) return;
    auto counter = self->_relativeScoreAndImmediateRankCounter;
    if (!counter) return;

    if (cfg.colorRank) {
      const int rank = static_cast<int32_t>(counter->get_immediateRank());
      Tint(self->_rankText, CR::RankColor(cfg, rank));
    }
    if (cfg.colorPercent) {
      const float percent = counter->get_relativeScore() * 100.0f;
      Tint(self->_relativeScoreText, CR::PercentColor(cfg, percent));
    }
  } catch (const std::exception& e) {
    ERROR("RefreshUI recolor failed: {}", e.what());
  } catch (...) {
    ERROR("RefreshUI recolor failed: unknown exception");
  }
}

// --- Eredményképernyő rank -----------------------------------------------------
MAKE_HOOK_MATCH(ResultsViewController_SetDataToUI, &ResultsViewController::SetDataToUI, void,
                ResultsViewController* self) {
  ResultsViewController_SetDataToUI(self);
  try {
    const CR::Config& cfg = CR::GetConfig();
    TMPro::TextMeshProUGUI* rankText = self->_rankText;
    if (!rankText) return;
    auto results = self->_levelCompletionResults;
    const bool cleared = results && results->levelEndStateType.value__ == 1;

    // Csak teljesített pályánál színezünk: bukásnál a játék saját szövege marad
    if (!cfg.enabled || !cfg.colorResultsRank || !cleared) {
      RestoreResultsColor(rankText);
      return;
    }
    if (!g_resultsTinted) {
      g_resultsDefault = rankText->get_color();
      g_haveResultsDefault = true;
    }
    Tint(rankText, CR::RankColor(cfg, static_cast<int32_t>(results->rank)));
    g_resultsTinted = true;
  } catch (const std::exception& e) {
    ERROR("Results recolor failed: {}", e.what());
  } catch (...) {
    ERROR("Results recolor failed: unknown exception");
  }
}

namespace CR {

void InstallHooks() {
  INSTALL_HOOK(PaperLogger, ImmediateRankUIPanel_RefreshUI);
  INSTALL_HOOK(PaperLogger, ResultsViewController_SetDataToUI);
}

}  // namespace CR
