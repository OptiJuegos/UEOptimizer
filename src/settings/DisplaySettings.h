#pragma once
#include "game/GameScanner.h"
#include <array>
#include <filesystem>
#include <string>

namespace ueopt {
// Standard Unreal Engine scalability groups stored in GameUserSettings.ini.
// -1 means leave the option untouched; 0..4 are quality levels.
inline constexpr std::array<const char*,7> kScalabilityKeys={{
  "sg.ViewDistanceQuality", "sg.AntiAliasingQuality",
  "sg.PostProcessQuality", "sg.ShadowQuality", "sg.TextureQuality",
  "sg.EffectsQuality", "sg.FoliageQuality"
}};
struct DisplaySettings {
  int width = 1920;
  int height = 1080;
  int fullscreen_mode = 1; // 0 exclusive, 1 borderless, 2 windowed
  bool vsync = false;
  bool dynamic_resolution = false;
  int fps_limit = 60; // 0 = no limit
  std::array<int,kScalabilityKeys.size()> quality{{-1,-1,-1,-1,-1,-1,-1}};
  // -1 means leave sg.ResolutionQuality untouched. Presets and the internal
  // resolution slider set this alongside r.ScreenPercentage in Engine.ini.
  int resolution_quality = -1;
};

// The scan determines a candidate Saved/Config/<platform> folder.
// An existing GameUserSettings.ini is preferred, but a missing one may be
// created there when another recognized game configuration exists.
std::filesystem::path FindGameUserSettingsIni(const ScanResult& scan);
bool ValidateDisplaySettings(const DisplaySettings& settings, std::string* error = nullptr);
bool LoadDisplaySettings(const std::filesystem::path& file, DisplaySettings& settings,
                         std::string* error = nullptr);
bool SaveDisplaySettings(const std::filesystem::path& file, const DisplaySettings& settings,
                         std::string* error = nullptr);
// Pantalla, FPS y ScalabilityGroups en una sola escritura y un respaldo.
bool SaveAllDisplaySettings(const std::filesystem::path& file, const DisplaySettings& settings,
                            std::string* error = nullptr);
bool PreviewAllDisplaySettings(const std::filesystem::path& file,
                               const DisplaySettings& settings,std::string& preview,
                               std::string* error = nullptr);
// Writes only explicitly selected sg.* keys, never changes resolution or VSync.
bool SaveScalabilitySettings(const std::filesystem::path& file, const DisplaySettings& settings,
                             std::string* error = nullptr);
bool RestoreDisplaySettings(const std::filesystem::path& file, std::string* error = nullptr);
}
