#include "config.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <utility>

namespace CR {

namespace {

constexpr const char* kConfigDir = "/sdcard/ModData/com.beatgames.beatsaber/Configs";
constexpr const char* kConfigFile = "/sdcard/ModData/com.beatgames.beatsaber/Configs/ColoredRatings.cfg";

std::string Trim(const std::string& s) {
  const auto b = s.find_first_not_of(" \t\r\n");
  if (b == std::string::npos) return "";
  const auto e = s.find_last_not_of(" \t\r\n");
  return s.substr(b, e - b + 1);
}

bool ParseBool(const std::string& v, bool fallback) {
  if (v == "1" || v == "true" || v == "yes" || v == "on") return true;
  if (v == "0" || v == "false" || v == "no" || v == "off") return false;
  return fallback;
}

Rgb FromHex(unsigned long n) {
  return Rgb{static_cast<float>((n >> 16) & 0xFF) / 255.0f, static_cast<float>((n >> 8) & 0xFF) / 255.0f,
             static_cast<float>(n & 0xFF) / 255.0f};
}

Config g_config;

std::string SlotFile(int slot) {
  return std::string(kConfigDir) + "/ColoredRatings.preset" + std::to_string(slot) + ".cfg";
}

}  // namespace

Config::Config() {
  // Alapértelmezett rank-színek (E, D, C, B, A, S, SS, SSS)
  rankColors = {FromHex(0xFF0000), FromHex(0xFF5500), FromHex(0xFFA700), FromHex(0xFFFF00),
                FromHex(0x00FF00), FromHex(0x4DFFB8), FromHex(0x00F0FF), FromHex(0xB266FF)};
  // Százalék-színek: 95+ lila, 90+ kék, 85+ piros, 80+ narancs, 70+ sárga, alatta fehér
  tiers = {PercentTier{95.0f, FromHex(0xB266FF)}, PercentTier{90.0f, FromHex(0x3FA9FF)},
           PercentTier{85.0f, FromHex(0xFF3B3B)}, PercentTier{80.0f, FromHex(0xFFA700)},
           PercentTier{70.0f, FromHex(0xFFFF00)}};
  percentBase = FromHex(0xFFFFFF);
}

Config& GetConfig() { return g_config; }

Rgb RankColor(const Config& config, int rank) {
  if (rank < 0 || rank >= kRankCount) return Rgb{1.0f, 1.0f, 1.0f};
  return config.rankColors[static_cast<size_t>(rank)];
}

Rgb PercentColor(const Config& config, float percent) {
  if (config.tiers.empty()) return config.percentBase;

  if (!config.smoothPercent) {
    // A küszöböket nem feltételezzük sorbarendezettnek: a legmagasabb teljesült küszöb nyer.
    const PercentTier* best = nullptr;
    for (const auto& t : config.tiers) {
      if (percent >= t.threshold && (!best || t.threshold > best->threshold)) best = &t;
    }
    return best ? best->color : config.percentBase;
  }

  // Sima átmenet: a színek a küszöbüknél pontosan érvényesek, köztük keverednek.
  // A legalsó küszöb alatt 10 százalékponton át a base színből keveredik.
  std::vector<std::pair<float, Rgb>> pts;
  pts.reserve(config.tiers.size() + 1);
  float lowest = 100.0f;
  for (const auto& t : config.tiers) {
    pts.emplace_back(t.threshold, t.color);
    lowest = std::min(lowest, t.threshold);
  }
  pts.emplace_back(std::max(0.0f, lowest - 10.0f), config.percentBase);
  std::sort(pts.begin(), pts.end(), [](const auto& a, const auto& b) { return a.first < b.first; });

  if (percent <= pts.front().first) return pts.front().second;
  if (percent >= pts.back().first) return pts.back().second;
  for (size_t i = 1; i < pts.size(); ++i) {
    if (percent <= pts[i].first) {
      const auto& a = pts[i - 1];
      const auto& b = pts[i];
      const float span = b.first - a.first;
      const float t = span <= 0.0001f ? 1.0f : (percent - a.first) / span;
      return Rgb{a.second.r + (b.second.r - a.second.r) * t, a.second.g + (b.second.g - a.second.g) * t,
                 a.second.b + (b.second.b - a.second.b) * t};
    }
  }
  return pts.back().second;
}

std::string ColorHex(const Rgb& c) {
  auto to = [](float v) { return static_cast<int>(std::clamp(v, 0.0f, 1.0f) * 255.0f + 0.5f); };
  char buf[8];
  std::snprintf(buf, sizeof(buf), "#%02X%02X%02X", to(c.r), to(c.g), to(c.b));
  return buf;
}

bool ParseHex(const std::string& text, Rgb& out) {
  std::string h = Trim(text);
  if (!h.empty() && h[0] == '#') h.erase(0, 1);
  if (h.size() != 6) return false;
  for (char c : h)
    if (!std::isxdigit(static_cast<unsigned char>(c))) return false;
  out = FromHex(std::strtoul(h.c_str(), nullptr, 16));
  return true;
}

void ParseConfig(const std::string& text, Config& out) {
  std::istringstream in(text);
  std::string line;
  while (std::getline(in, line)) {
    line = Trim(line);
    if (line.empty() || line[0] == '#' || line[0] == ';') continue;
    const auto eq = line.find('=');
    if (eq == std::string::npos) continue;
    const std::string key = Trim(line.substr(0, eq));
    const std::string value = Trim(line.substr(eq + 1));

    if (key == "enabled") out.enabled = ParseBool(value, out.enabled);
    else if (key == "colorRank") out.colorRank = ParseBool(value, out.colorRank);
    else if (key == "colorResultsRank") out.colorResultsRank = ParseBool(value, out.colorResultsRank);
    else if (key == "colorPercent") out.colorPercent = ParseBool(value, out.colorPercent);
    else if (key == "smoothPercent") out.smoothPercent = ParseBool(value, out.smoothPercent);
    else if (key == "tierCount") {
      const int n = std::clamp(std::atoi(value.c_str()), kMinTiers, kMaxTiers);
      out.tiers.resize(static_cast<size_t>(n), out.tiers.empty() ? PercentTier{} : out.tiers.back());
    }
    else if (key == "percentBase") ParseHex(value, out.percentBase);
    else if (key.rfind("slot", 0) == 0) {
      for (int i = 1; i <= kSlotCount; ++i)
        if (key == "slot" + std::to_string(i) + ".name") out.slotNames[static_cast<size_t>(i - 1)] = CleanSlotName(value);
    }
    else if (key.rfind("rank.", 0) == 0) {
      const std::string name = key.substr(5);
      for (int i = 0; i < kRankCount; ++i)
        if (name == kRankNames[static_cast<size_t>(i)]) ParseHex(value, out.rankColors[static_cast<size_t>(i)]);
    } else if (key.rfind("tier", 0) == 0 && key.size() > 5) {
      // tier1.threshold / tier12.color
      const auto dot = key.find('.');
      if (dot != std::string::npos && dot > 4) {
        const int idx = std::atoi(key.substr(4, dot - 4).c_str()) - 1;
        const std::string field = key.substr(dot);
        if (idx >= 0 && idx < kMaxTiers) {
          if (out.tiers.size() <= static_cast<size_t>(idx))
            out.tiers.resize(static_cast<size_t>(idx) + 1, out.tiers.empty() ? PercentTier{} : out.tiers.back());
          auto& t = out.tiers[static_cast<size_t>(idx)];
          if (field == ".threshold") {
            char* end = nullptr;
            const float v = std::strtof(value.c_str(), &end);
            if (end != value.c_str()) t.threshold = std::clamp(v, 0.0f, 100.0f);
          } else if (field == ".color") {
            ParseHex(value, t.color);
          }
        }
      }
    }
  }
}

std::string SerializeConfig(const Config& c) {
  auto b = [](bool v) { return v ? "true" : "false"; };
  std::string s;
  s += "# ColoredRatings beallitasok (kezzel is szerkesztheto)\n";
  s += std::string("enabled=") + b(c.enabled) + "\n";
  s += std::string("colorRank=") + b(c.colorRank) + "\n";
  s += std::string("colorResultsRank=") + b(c.colorResultsRank) + "\n";
  s += std::string("colorPercent=") + b(c.colorPercent) + "\n";
  s += std::string("smoothPercent=") + b(c.smoothPercent) + "\n";
  s += "# rank szinek (E, D, C, B, A, S, SS, SSS)\n";
  for (int i = 0; i < kRankCount; ++i)
    s += std::string("rank.") + kRankNames[static_cast<size_t>(i)] + "=" + ColorHex(c.rankColors[static_cast<size_t>(i)]) + "\n";
  s += "# szazalek szinek: a legmagasabb teljesult kuszob nyer, alatta a percentBase\n";
  s += "tierCount=" + std::to_string(c.tiers.size()) + "\n";
  for (int i = 0; i < static_cast<int>(c.tiers.size()); ++i) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%.1f", c.tiers[static_cast<size_t>(i)].threshold);
    s += "tier" + std::to_string(i + 1) + ".threshold=" + buf + "\n";
    s += "tier" + std::to_string(i + 1) + ".color=" + ColorHex(c.tiers[static_cast<size_t>(i)].color) + "\n";
  }
  for (int i = 1; i <= kSlotCount; ++i)
    s += "slot" + std::to_string(i) + ".name=" + c.slotNames[static_cast<size_t>(i - 1)] + "\n";
  s += "percentBase=" + ColorHex(c.percentBase) + "\n";
  return s;
}

void LoadConfig() {
  try {
    std::ifstream in(kConfigFile);
    if (in) {
      std::stringstream buf;
      buf << in.rdbuf();
      ParseConfig(buf.str(), g_config);
    } else {
      SaveConfig();  // első indításkor létrehozzuk az alapértelmezettekkel
    }
  } catch (...) {
  }
}

void SaveConfig() {
  try {
    std::filesystem::create_directories(kConfigDir);
    std::ofstream out(kConfigFile, std::ios::trunc);
    out << SerializeConfig(g_config);
  } catch (...) {
  }
}

Config Default2Preset() {
  Config c;
  // E, D, C, B, A, S, SS, SSS
  c.rankColors = {FromHex(0x660000), FromHex(0x990000), FromHex(0xFF0000), FromHex(0xFF8000),
                  FromHex(0xFFFF00), FromHex(0x2E9BFF), FromHex(0xFFFFFF), FromHex(0xFFFFFF)};
  // 95+ fehér, 90+ rózsaszín, 85+ világoskék, 80+ zöld, 75+ sárga, 70+ narancs, alatta vörös
  c.tiers = {PercentTier{95.0f, FromHex(0xFFFFFF)}, PercentTier{90.0f, FromHex(0xFF66CC)},
             PercentTier{85.0f, FromHex(0x66CCFF)}, PercentTier{80.0f, FromHex(0x00FF00)},
             PercentTier{75.0f, FromHex(0xFFFF00)}, PercentTier{70.0f, FromHex(0xFF8000)}};
  c.percentBase = FromHex(0xFF0000);
  return c;
}

std::string CleanSlotName(const std::string& name) {
  std::string out;
  for (char c : name)
    if (static_cast<unsigned char>(c) >= 0x20 && c != 0x7F) out += c;
  out = Trim(out);
  if (out.size() > static_cast<size_t>(kMaxSlotName)) {
    size_t cut = kMaxSlotName;
    // UTF-8 karakter közepén nem vágunk
    while (cut > 0 && (static_cast<unsigned char>(out[cut]) & 0xC0) == 0x80) --cut;
    out = Trim(out.substr(0, cut));
  }
  return out;
}

std::string SlotLabel(const Config& config, int slot) {
  if (slot >= 1 && slot <= kSlotCount) {
    const std::string& name = config.slotNames[static_cast<size_t>(slot - 1)];
    if (!name.empty()) return name;
  }
  return "slot " + std::to_string(slot);
}

void CopyColors(const Config& from, Config& to) {
  to.rankColors = from.rankColors;
  to.tiers = from.tiers;
  to.percentBase = from.percentBase;
}

bool SlotExists(int slot) {
  std::error_code ec;
  return std::filesystem::exists(SlotFile(slot), ec);
}

bool SaveSlot(int slot) {
  try {
    std::filesystem::create_directories(kConfigDir);
    std::ofstream out(SlotFile(slot), std::ios::trunc);
    out << SerializeConfig(g_config);
    out.flush();
    return static_cast<bool>(out);
  } catch (...) {
    return false;
  }
}

bool LoadSlot(int slot) {
  try {
    std::ifstream in(SlotFile(slot));
    if (!in) return false;
    std::stringstream buf;
    buf << in.rdbuf();
    const std::string text = buf.str();
    // A percentBase az utolsó kiírt sor: ha hiányzik, a fájl üres vagy csonka
    if (text.find("percentBase=") == std::string::npos) return false;
    Config loaded;
    ParseConfig(text, loaded);
    CopyColors(loaded, g_config);
    SaveConfig();
    return true;
  } catch (...) {
    return false;
  }
}

}  // namespace CR
