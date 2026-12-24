#pragma once

#include <array>
#include <string>
#include <vector>

// Colored Ratings beállítások. Egyszerű "kulcs=érték" fájl (kézzel is szerkeszthető):
//   /sdcard/ModData/com.beatgames.beatsaber/Configs/ColoredRatings.cfg

namespace CR {

struct Rgb {
  float r = 1.0f, g = 1.0f, b = 1.0f;
};

// A RankModel.Rank enum sorrendje: E=0, D=1, C=2, B=3, A=4, S=5, SS=6, SSS=7
inline constexpr int kRankCount = 8;
inline constexpr std::array<const char*, kRankCount> kRankNames{"E", "D", "C", "B", "A", "S", "SS", "SSS"};

inline constexpr int kMinTiers = 1;
inline constexpr int kMaxTiers = 12;

inline constexpr int kSlotCount = 3;       // mentőhelyek száma
inline constexpr int kMaxSlotName = 12;    // hosszabb név nem fér ki a gombokra

struct PercentTier {
  float threshold = 100.0f;  // százalék (pl. 95 = 95% vagy több)
  Rgb color;
};

struct Config {
  bool enabled = true;
  bool colorRank = true;          // a pálya közbeni rank betű
  bool colorResultsRank = true;   // a rank az eredményképernyőn
  bool colorPercent = true;       // a pálya közbeni százalék
  bool smoothPercent = false;     // folyamatos átmenet a küszöb-színek között

  std::array<Rgb, kRankCount> rankColors{};
  std::vector<PercentTier> tiers;               // tetszőleges számú küszöb (kMinTiers..kMaxTiers)
  Rgb percentBase;                              // a legalsó küszöb alatt
  std::array<std::string, kSlotCount> slotNames;  // a mentőhelyek saját nevei (üres = "slot N")

  Config();
};

Config& GetConfig();

Rgb RankColor(const Config& config, int rank);
Rgb PercentColor(const Config& config, float percent);

std::string ColorHex(const Rgb& c);
bool ParseHex(const std::string& text, Rgb& out);

void ParseConfig(const std::string& text, Config& out);
std::string SerializeConfig(const Config& config);

void LoadConfig();
void SaveConfig();

// --- Presetek -------------------------------------------------------------------
// Egy preset csak a színeket viszi (rank + százalék küszöbök), a ki/be kapcsolókat nem.
// Az "alap" preset maga a Config() alapértéke.
Config Default2Preset();
void CopyColors(const Config& from, Config& to);

std::string CleanSlotName(const std::string& name);       // vezérlőkarakterek ki, max. kMaxSlotName
std::string SlotLabel(const Config& config, int slot);  // a megjelenő név; slot: 1..kSlotCount

bool SlotExists(int slot);  // slot: 1..kSlotCount
bool SaveSlot(int slot);    // a mostani beállítást menti a helyre
bool LoadSlot(int slot);    // a hely színeit tölti be a mostani beállításba, és menti

}  // namespace CR
