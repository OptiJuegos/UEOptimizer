#pragma once
#include <array>
#include <cstddef>
#include <filesystem>
#include <string>

namespace ueopt {
struct ScanResult;
enum GraphicsSettingIndex : std::size_t {
  kGraphicsShadows, kGraphicsMotionBlur, kGraphicsBloom,
  kGraphicsAmbientOcclusion, kGraphicsReflections, kGraphicsScreenPercentage,
  kGraphicsSettingsCount
};
struct OptimizationSettings {
  bool shadows = true;
  bool motion_blur = false;
  bool bloom = true;
  bool ambient_occlusion = true;
  bool reflections = true;
  int screen_percentage = 85;
  // Standalone presets write every field. UI controls opt in individually.
  std::array<bool,kGraphicsSettingsCount> write_graphics{{true,true,true,true,true,true}};
};
enum class OptimizationPreset { Balanced, Ultra, Quality };
// Documented texture streaming console variables from the UE4/UE5 engine.
// Explicit 0/1 controls only; unknown/unsupported games keep their original
// value, and these options are never applied automatically by a preset.
inline constexpr std::array<const char*, 3> kStreamingExtraKeys{{
  "r.Streaming.LimitPoolSizeToVRAM",
  "r.Streaming.UsePerTextureBias",
  "r.Streaming.DefragDynamicBounds"
}};
// Optional GPU crash diagnostics controls. Never change them on startup or
// as part of a graphics preset: disabling diagnostics can hide crash evidence.
inline constexpr std::array<const char*,7> kGpuCrashDiagnosticKeys{{
  "r.GPUCrash.Collectionenable",
  "r.GPUCrash.DataDepth",
  "r.GPUCrashDebugging.Aftermath.Callstack",
  "r.GPUCrashDebugging.Aftermath.Enabled",
  "r.GPUCrashDebugging.Aftermath.Markers",
  "r.GPUCrashDebugging",
  "r.GPUCrashDump"
}};
// Requested parallel-processing experiment, not a list of guaranteed engine
// CVars. Unreal versions and packaged games may ignore many of these names.
// Keep the complete selection isolated from presets and shader/PSO controls.
inline constexpr const char* kParallelExperimentalKeys[]{
  "r.ParallelAnimationCacheConversion",
  "r.ParallelAnimationCacheConversionAsync",
  "r.ParallelAnimationCacheStreaming",
  "r.ParallelAnimationCompression",
  "r.ParallelAnimationCompressionAsync",
  "r.ParallelAnimationEvaluation",
  "r.ParallelAnimationRetargeting",
  "r.ParallelAnimationRetargetingAsync",
  "r.ParallelAnimationStreaming",
  "r.ParallelAnimationStreamingAsync",
  "r.ParallelAnimationUpdate",
  "r.ParallelAsyncComputeSkinCache",
  "r.ParallelAsyncComputeTranslucency",
  "r.ParallelBasePass",
  "r.ParallelBatchDispatch",
  "r.ParallelCulling",
  "r.ParallelDestruction",
  "r.ParallelDistanceField",
  "r.ParallelDistributedScene",
  "r.ParallelGraphics",
  "r.ParallelInitViews",
  "r.ParallelLandscapeLayerUpdate",
  "r.ParallelLandscapeSplatAtlas",
  "r.ParallelLandscapeSplineSegmentCalc",
  "r.ParallelLandscapeSplineUpdate",
  "r.ParallelLightingBuild",
  "r.ParallelLightingComposition",
  "r.ParallelLightingInject",
  "r.ParallelLightingPropagation",
  "r.ParallelLightingSetup",
  "r.ParallelMeshBuildUseJobCulling",
  "r.ParallelMeshBuildUseJobMerging",
  "r.ParallelMeshDrawCommands",
  "r.ParallelMeshMerge",
  "r.ParallelMeshProcessing",
  "r.ParallelNavBoundsCalc",
  "r.ParallelNavBoundsInit",
  "r.ParallelNavBoundsUpdate",
  "r.ParallelNavOctreeUpdate",
  "r.ParallelParticleUpdate",
  "r.ParallelPhysicsScene",
  "r.ParallelPhysicsStepAsync",
  "r.ParallelPostProcessing",
  "r.ParallelPrePass",
  "r.ParallelReflectionCaptures",
  "r.ParallelReflectionEnvironment",
  "r.ParallelRendering",
  "r.ParallelRenderUploads",
  "r.ParallelSceneCapture",
  "r.ParallelSceneColorGather",
  "r.ParallelShaderCompile",
  "r.ParallelSkeletalClothBoundsCalc",
  "r.ParallelSkeletalClothGather",
  "r.ParallelSkeletalClothPrepareSim",
  "r.ParallelSkeletalClothSimulate",
  "r.ParallelSkeletalClothSkinning",
  "r.ParallelSkeletalClothUpdate",
  "r.ParallelSkeletalClothUpdateBounds",
  "r.ParallelSkeletalClothUpdateVerts",
  "r.ParallelTaskShaderCompilation",
  "r.ParallelTonemapping",
  "r.ParallelTranslucency",
  "r.ParallelVelocity",
  "r.ParallelZPrepass"
};
inline constexpr std::size_t kParallelExperimentalCount =
  sizeof(kParallelExperimentalKeys)/sizeof(kParallelExperimentalKeys[0]);
// -1 = conservar clave existente, 0 = aplicar tweak.
// logging: -1 = conservar, 0 = solo fatal, 1 = errores, 2 = advertencias.
struct AdvancedTweaks {
  int logging = -1;
  std::array<int, 5> performance{{-1,-1,-1,-1,-1}};
  // Detected values are shown without rewriting them. Sliders are opt-in.
  int view_distance_percent = -1;  // -1 if absent, otherwise detected percent
  int shadow_resolution = -1;     // -1 if absent
  int anti_aliasing_method = -1;  // -1 if absent, 0..4 if detected
  int particle_spawn_percent = -1; // -1 if absent, 0..100 when adjusted
  int volumetric_fog = -1;        // -1 if absent, 0 off, positive on
  int depth_of_field_quality = -1; // -1 if absent, 0 off, positive on
  int max_anisotropy = -1;         // -1 if absent, detected 1..16
  int lens_flare_quality = -1;     // -1 if absent, 0 off, positive on
  int light_shaft_quality = -1;    // -1 if absent, 0 off, 1 on
  int chromatic_aberration_quality = -1; // -1 if absent, 0 off, positive on
  int pso_cache_enabled = -1;       // -1 absent, 0 disabled, 1 enabled
  int pso_startup_mode = -1;        // -1 absent, 0..3 from the game
  double async_loading_limit_ms = -1.0; // -1 absent; existing decimal values supported
  int texture_update_frames = -1;   // -1 absent; r.Streaming.FramesForFullUpdate
  int pso_background_batch_size = -1; // -1 absent; batch size for background PSOs
  int texture_pool_mb = -1; // -1 absent; r.Streaming.PoolSize
  int texture_mip_bias = -1; // -1 absent; r.Streaming.MipBias
  int grass_density_percent = -1; // -1 absent; grass.DensityScale
  int foliage_density_percent = -1; // -1 absent; foliage.DensityScale
  int film_grain = -1; // -1 absent; r.FilmGrain 0/1
  int sharpen_tenths = -1; // -1 absent; r.Tonemapper.Sharpen in 0.1 steps
  int fog_grid_pixel_size = -1; // -1 absent; r.VolumetricFog.GridPixelSize
  int nanite_pixels_per_edge_tenths = -1; // -1 absent; r.Nanite.MaxPixelsPerEdge
  int pso_batch_size = -1; // -1 absent; r.ShaderPipelineCache.BatchSize
  int pso_batch_time_ms = -1; // -1 absent; r.ShaderPipelineCache.BatchTime
  std::array<int,kStreamingExtraKeys.size()> streaming_extras{{-1,-1,-1}};
  std::array<bool,kStreamingExtraKeys.size()> write_streaming_extras{{false,false,false}};
  // -1 = not detected; nonnegative values are read-only observations.
  std::array<int,kGpuCrashDiagnosticKeys.size()> gpu_crash_diagnostics = [] {
    std::array<int,kGpuCrashDiagnosticKeys.size()> values{};
    values.fill(-1);
    return values;
  }();
  std::array<int,kParallelExperimentalCount> parallel_detected = [] {
    std::array<int,kParallelExperimentalCount> values{};
    values.fill(-1);
    return values;
  }();
  // Each optional visual effect is untouched until explicitly selected.
  // -1 = keep, 0 = reduced/off, 1 = enabled/default.
  std::array<int,21> graphic_effect_choices = [] {
    std::array<int,21> choices{};
    choices.fill(-1);
    return choices;
  }();
  std::array<std::string,21> graphic_effect_detected{};
  std::array<int,19> graphic_quality_choices = [] {
    std::array<int,19> choices{};
    choices.fill(-1);
    return choices;
  }();
  std::array<std::string,19> graphic_quality_detected{};
  bool write_view_distance = false;
  bool write_shadow_resolution = false;
  bool write_anti_aliasing = false; // opt-in: 0 = off, 2 = TAA when re-enabled
  bool write_particle_spawn = false;
  bool write_volumetric_fog = false;
  bool write_depth_of_field = false;
  bool write_max_anisotropy = false;
  bool write_lens_flare = false;
  bool write_light_shafts = false; // opt-in, 0 off / 1 on
  bool write_chromatic_aberration = false;
  bool write_pso_cache = false;
  bool write_pso_startup_mode = false; // opt-in Background (2)
  bool write_shader_async = false; // opt-in shader compiler and async PSO pipeline bundle
  bool write_disable_gpu_crash_diagnostics = false; // opt-in all seven diagnostics = 0
  bool write_parallel_experimental = false; // opt-in all requested parallel keys = 1
  bool write_async_loading_limit = false; // opt-in whole milliseconds 1..10
  bool write_texture_update_frames = false; // opt-in 1..15 frames
  bool write_pso_background_batch_size = false; // opt-in 1..32 PSOs
  bool write_texture_pool = false; // opt-in 256/512/1024/2048/4096 MB
  bool write_texture_mip_bias = false; // opt-in 0..10
  bool write_grass_density = false; // opt-in 0/50/75/100 percent
  bool write_foliage_density = false; // opt-in 0/10/50/75/100 percent
  bool write_film_grain = false; // opt-in 0/1
  bool write_sharpen = false; // opt-in 0..20 tenths
  bool write_fog_grid = false; // opt-in 8/16/32/64 pixels
  bool write_nanite_pixels = false; // opt-in 5..40 tenths, UE5 only UI
  bool write_pso_batch_size = false; // opt-in 1..64 PSOs
  bool write_pso_batch_time = false; // opt-in 1..32 milliseconds
};
inline constexpr std::array<int,31> kViewDistanceChoices{{2,5,10,15,20,25,30,35,40,45,50,55,60,65,70,75,80,85,90,95,100,105,110,115,120,125,130,135,140,145,150}};
inline constexpr std::array<int,8> kShadowResolutionChoices{{32,64,128,256,512,1024,2048,4096}};
inline constexpr std::array<int,5> kFoliageDensityChoices{{0,10,50,75,100}};
inline constexpr std::array<const char*, 5> kAdvancedTweakKeys{{
  "r.VolumetricFog", "r.ViewDistanceScale", "r.MaxAnisotropy",
  "r.EmitterSpawnRateScale", "r.Shadow.MaxResolution"
}};
inline constexpr std::array<const char*, 5> kAdvancedTweakValues{{
  "0", "0.65", "2", "0.75", "512"
}};
bool ValidateAdvancedTweaks(const AdvancedTweaks& tweaks, std::string* error = nullptr);
bool LoadAdvancedTweaks(const std::filesystem::path& engine_ini,
                        AdvancedTweaks& tweaks, std::string* error = nullptr);
bool ApplyAdvancedTweaks(const std::filesystem::path& engine_ini,
                         const AdvancedTweaks& tweaks, std::string* error = nullptr);
OptimizationSettings PresetSettings(OptimizationPreset preset);
bool ValidateSettings(const OptimizationSettings& settings, std::string* error = nullptr);
bool SavePreset(const std::filesystem::path& path,
                const OptimizationSettings& settings, std::string* error = nullptr);
bool LoadPreset(const std::filesystem::path& path,
                OptimizationSettings& settings, std::string* error = nullptr);
// Ubicacion Engine.ini en Saved/Config existente encontrada por Scan.
std::filesystem::path FindEngineIni(const ScanResult& scan);
bool ApplySettings(const std::filesystem::path& engine_ini,
                   const OptimizationSettings& settings, std::string* error = nullptr);
// Guarda graficos y tweaks en una sola escritura de Engine.ini.
bool ApplySettingsAndTweaks(const std::filesystem::path& engine_ini,
                            const OptimizationSettings& settings,
                            const AdvancedTweaks& tweaks, std::string* error = nullptr,
                            bool force_dx11 = false);
// Dry-run: same transformations as ApplySettingsAndTweaks, without writing or
// creating a backup. Reports modified/added keys and validates inputs.
bool PreviewSettingsAndTweaks(const std::filesystem::path& engine_ini,
                             const OptimizationSettings& settings,
                             const AdvancedTweaks& tweaks,std::string& preview,
                             std::string* error=nullptr,bool force_dx11=false);
// Consulta si el Engine.ini elegido ya contiene el override DX11.
bool LoadForcedDx11(const std::filesystem::path& engine_ini, bool& forced,
                    std::string* error = nullptr);
bool LoadEngineSettings(const std::filesystem::path& engine_ini,
                        OptimizationSettings& settings, std::string* error = nullptr);
bool RestoreBackup(const std::filesystem::path& engine_ini,
                   std::string* error = nullptr);
std::filesystem::path BackupPath(const std::filesystem::path& engine_ini);
}  // namespace ueopt
