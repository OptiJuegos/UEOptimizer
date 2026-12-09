#pragma once
#include <array>
#include <filesystem>
#include <string>

namespace ueopt {
inline constexpr std::array<const char*,42> kUE3Keys{{
  "DynamicShadows", "MotionBlur", "Bloom", "AmbientOcclusion",
  "bAllowPostprocessFXAA", "bAllowLightShafts", "ScreenPercentage", "MaxAnisotropy",
  "DepthOfField", "Distortion", "ResX", "ResY",
  "DynamicLights", "bAllowHighQualityMaterials", "ParticleLODBias",
  "SpeedTreeLeaves", "StaticDecals",
  "LensFlares", "FogVolumes", "DynamicDecals", "LightEnvironmentShadows",
  "DetailMode", "MaxDrawDistanceScale",
  "MaxShadowResolution", "MaxWholeSceneDominantShadowResolution",
  "AllowRadialBlur", "bAllowPostprocessMLAA", "bAllowTemporalAA",
  "bAllowSeparateTranslucency", "UnbatchedDecals", "SpeedTreeFronds",
  "AllowSubsurfaceScattering", "AllowImageReflections",
  "AllowImageReflectionShadowing", "bAllowWholeSceneDominantShadows",
  "bAllowDetailShadows", "bAllowTranslucency", "bAllowParticleShadows",
  "CompositeDynamicLights", "AdvancedDepthOfField",
  "bAllowPostProcessing", "FilteredDistortion"
}};
inline constexpr size_t kUE3ExtraEffectFirst = 25;
using UE3Values = std::array<int,kUE3Keys.size()>;
using UE3Presence = std::array<bool,kUE3Keys.size()>;
// Index 12 in the slider list is a special, global texture cap; it is NOT
// kUE3Keys[12] (DynamicLights).
inline constexpr std::array<int,9> kUE3SliderIndices{{6,7,10,12,14,21,22,23,24}};
constexpr bool IsUE3BooleanKey(size_t i) {
  return i<6 || i==8 || i==9 || i==12 || i==13 || i==15 || i==16 ||
         (i>=17 && i<=20) || (i>=kUE3ExtraEffectFirst && i<kUE3Keys.size());
}
constexpr bool IsUE3NumericKey(size_t i) {
  return i==6 || i==7 || i==10 || i==11 || i==14 || (i>=21 && i<=24);
}
// -1 means preserve the current INI key, without a visible 'Mantener' button.
struct UE3Options {
  UE3Values chosen = [] { UE3Values result; result.fill(-1); return result; }();
  // Global texture limit is only written when the user changes its slider.
  int texture_max_lod = -1;
  // Optional UE3 [SystemSettings] Fullscreen=True/False, only if present.
  int fullscreen = -1;
};
enum class UE3VisualPreset {Ultra,Balanced,Quality};
// Stage only recognized UE3 [SystemSettings] values. Quality may restore
// native monitor resolution when both ResX/ResY exist and are lower.
// Fullscreen and the global texture-group limit are always preserved.
bool SelectUE3VisualPreset(UE3Options& options,const UE3Values& detected,
                           const UE3Presence& available,UE3VisualPreset preset,
                           int native_width,int native_height);
// Display values always come from the INI; only a difference becomes pending.
// Returns false when the key is unavailable or does not contain a valid boolean.
bool SetUE3BooleanOption(UE3Options& options,
                         const UE3Values& detected,
                         const UE3Presence& available,
                         size_t index,bool enabled);
// Selects a complete ResX/ResY pair; never writes only one coordinate.
// Returning false means unavailable, invalid or already selected.
bool SetUE3Resolution(UE3Options& options,
                      const UE3Values& detected,
                      const UE3Presence& available,
                      int width,int height);
bool SetUE3Fullscreen(UE3Options& options,int detected,bool available,
                      bool enabled);
struct UE3TextureLODInfo {
  int groups = 0;
  int lowest = -1;
  int highest = -1;
  int original_highest = -1;
  bool reduced_from_backup = false;
};
// Drop only selections whose keys are absent in [SystemSettings]. Never
// synthesize missing keys or use values from [SystemSettingsBucket*].
void DiscardUnavailableUE3Options(UE3Options& options,
                                 const UE3Presence& available,
                                 bool texture_lod_available);
// Reads only [SystemSettings], never [SystemSettingsBucket1..5] defaults.
bool LoadUE3Settings(const std::filesystem::path& ini,UE3Values& values,
                     std::string* error=nullptr,
                     UE3Presence* present=nullptr);
bool LoadUE3Fullscreen(const std::filesystem::path& ini,int& value,
                       bool& available,std::string* error=nullptr);
bool LoadUE3TextureMaxLOD(const std::filesystem::path& ini,int& value,
                          std::string* error=nullptr,bool* available=nullptr,
                          UE3TextureLODInfo* info=nullptr);
bool PreviewUE3Settings(const std::filesystem::path& ini,const UE3Options& options,
                        std::string& preview,std::string* error=nullptr);
bool ApplyUE3Settings(const std::filesystem::path& ini,const UE3Options& options,
                      std::string* error=nullptr);
bool RestoreUE3Settings(const std::filesystem::path& ini,std::string* error=nullptr);
std::filesystem::path UE3BackupPath(const std::filesystem::path& ini);
}
