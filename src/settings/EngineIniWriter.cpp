#include "EngineIniWriter.h"
#include "IniDocument.h"
#include "settings/modern/GraphicsEffects.h"
#include <array>
#include <vector>

namespace ueopt::ini {
static std::array<CVar, 6> CVars(const OptimizationSettings& s) {
  return {{{"r.ShadowQuality", s.shadows ? "2" : "0"},
           {"r.MotionBlurQuality", s.motion_blur ? "3" : "0"},
           {"r.BloomQuality", s.bloom ? "3" : "0"},
           {"r.AmbientOcclusionLevels", s.ambient_occlusion ? "2" : "0"},
           {"r.SSR.Quality", s.reflections ? "2" : "0"},
           {"r.ScreenPercentage", std::to_string(s.screen_percentage)}}};
}
std::string ModifyIni(const std::string& original, const OptimizationSettings& settings) {
  const auto cvars = CVars(settings);
  std::vector<CVar> selected;
  for(size_t i=0;i<cvars.size();++i)
    if(settings.write_graphics[i]) selected.push_back(cvars[i]);
  return UpdateSelectedKeys(original,"SystemSettings",selected);
}
static std::vector<CVar> AdvancedCVars(const AdvancedTweaks& tweaks) {
  std::vector<CVar> vars;
  for(size_t i=0;i<kAdvancedTweakKeys.size();++i)
    if(tweaks.performance[i]==0 && !(i==1&&tweaks.write_view_distance) &&
       !(i==4&&tweaks.write_shadow_resolution) &&
       !(i==0&&tweaks.write_volumetric_fog) &&
       !(i==3&&tweaks.write_particle_spawn) &&
       !(i==2&&tweaks.write_max_anisotropy))
      vars.push_back({kAdvancedTweakKeys[i],kAdvancedTweakValues[i]});
  if(tweaks.write_view_distance) {
    const int percent=tweaks.view_distance_percent;
    const std::string value=std::to_string(percent/100)+"."+
      (percent%100<10?"0":"")+std::to_string(percent%100);
    vars.push_back({"r.ViewDistanceScale",value});
  }
  if(tweaks.write_shadow_resolution)
    vars.push_back({"r.Shadow.MaxResolution",std::to_string(tweaks.shadow_resolution)});
  if(tweaks.write_anti_aliasing)
    vars.push_back({"r.AntiAliasingMethod",std::to_string(tweaks.anti_aliasing_method)});
  if(tweaks.write_particle_spawn) {
    const int percent=tweaks.particle_spawn_percent;
    vars.push_back({"r.EmitterSpawnRateScale",std::to_string(percent/100)+"."+
      (percent%100<10?"0":"")+std::to_string(percent%100)});
  }
  if(tweaks.write_volumetric_fog)
    vars.push_back({"r.VolumetricFog",std::to_string(tweaks.volumetric_fog)});
  if(tweaks.write_depth_of_field)
    vars.push_back({"r.DepthOfFieldQuality",std::to_string(tweaks.depth_of_field_quality)});
  if(tweaks.write_max_anisotropy)
    vars.push_back({"r.MaxAnisotropy",std::to_string(tweaks.max_anisotropy)});
  if(tweaks.write_lens_flare)
    vars.push_back({"r.LensFlareQuality",std::to_string(tweaks.lens_flare_quality)});
  if(tweaks.write_light_shafts)
    vars.push_back({"r.LightShaftQuality",std::to_string(tweaks.light_shaft_quality)});
  if(tweaks.write_chromatic_aberration)
    vars.push_back({"r.SceneColorFringeQuality",std::to_string(tweaks.chromatic_aberration_quality)});
  if(tweaks.write_pso_cache)
    vars.push_back({"r.ShaderPipelineCache.Enabled",std::to_string(tweaks.pso_cache_enabled)});
  if(tweaks.write_pso_startup_mode)
    vars.push_back({"r.ShaderPipelineCache.StartupMode",std::to_string(tweaks.pso_startup_mode)});
  if(tweaks.write_shader_async)
    vars.push_back({"r.AsyncPipelineCompile","1"});
  if(tweaks.write_disable_gpu_crash_diagnostics)
    for(const auto* key:kGpuCrashDiagnosticKeys)
      vars.push_back({key,"0"});
  if(tweaks.write_parallel_experimental)
    for(const auto* key:kParallelExperimentalKeys)
      vars.push_back({key,"1"});
  if(tweaks.write_async_loading_limit)
    vars.push_back({"s.AsyncLoadingTimeLimit",
      std::to_string(static_cast<int>(tweaks.async_loading_limit_ms))+".0"});
  if(tweaks.write_texture_update_frames)
    vars.push_back({"r.Streaming.FramesForFullUpdate",
      std::to_string(tweaks.texture_update_frames)});
  if(tweaks.write_pso_background_batch_size)
    vars.push_back({"r.ShaderPipelineCache.BackgroundBatchSize",
      std::to_string(tweaks.pso_background_batch_size)});
  if(tweaks.write_texture_pool)
    vars.push_back({"r.Streaming.PoolSize",std::to_string(tweaks.texture_pool_mb)});
  if(tweaks.write_texture_mip_bias)
    vars.push_back({"r.Streaming.MipBias",std::to_string(tweaks.texture_mip_bias)});
  if(tweaks.write_grass_density)
    vars.push_back({"grass.DensityScale",
      std::to_string(tweaks.grass_density_percent/100)+"."+
      (tweaks.grass_density_percent%100<10?"0":"")+
      std::to_string(tweaks.grass_density_percent%100)});
  if(tweaks.write_foliage_density)
    vars.push_back({"foliage.DensityScale",
      std::to_string(tweaks.foliage_density_percent/100)+"."+
      (tweaks.foliage_density_percent%100<10?"0":"")+
      std::to_string(tweaks.foliage_density_percent%100)});
  if(tweaks.write_film_grain)
    vars.push_back({"r.FilmGrain",std::to_string(tweaks.film_grain)});
  if(tweaks.write_sharpen)
    vars.push_back({"r.Tonemapper.Sharpen",
      std::to_string(tweaks.sharpen_tenths/10)+"."+
      std::to_string(tweaks.sharpen_tenths%10)});
  if(tweaks.write_fog_grid)
    vars.push_back({"r.VolumetricFog.GridPixelSize",
      std::to_string(tweaks.fog_grid_pixel_size)});
  if(tweaks.write_nanite_pixels)
    vars.push_back({"r.Nanite.MaxPixelsPerEdge",
      std::to_string(tweaks.nanite_pixels_per_edge_tenths/10)+"."+
      std::to_string(tweaks.nanite_pixels_per_edge_tenths%10)});
  if(tweaks.write_pso_batch_size)
    vars.push_back({"r.ShaderPipelineCache.BatchSize",std::to_string(tweaks.pso_batch_size)});
  if(tweaks.write_pso_batch_time)
    vars.push_back({"r.ShaderPipelineCache.BatchTime",std::to_string(tweaks.pso_batch_time_ms)});
  for(size_t i=0;i<kStreamingExtraKeys.size();++i)
    if(tweaks.write_streaming_extras[i])
      vars.push_back({kStreamingExtraKeys[i],
                      std::to_string(tweaks.streaming_extras[i])});
  return vars;
}
std::string ModifyAdvancedIni(const std::string& original,const AdvancedTweaks& tweaks) {
  auto result=original;
  if(tweaks.logging>=0) {
    const char* value=tweaks.logging==0?"none":tweaks.logging==1?"Error":"Warning";
    result=UpdateSelectedKeys(result,"Core.Log",{{"Global",value}});
  }
  result=UpdateSelectedKeys(result,"SystemSettings",AdvancedCVars(tweaks));
  if(tweaks.write_shader_async) {
    const std::vector<CVar> compiler{{
      "bAllowAsynchronousShaderCompiling","True"
    },{
      "bAllowCompilingThroughWorkers","True"
    }};
    result=UpdateSelectedKeys(result,"DevOptions.Shaders",compiler);
    // Existing overrides must agree with the explicitly selected bundle.
    result=UpdateExistingKeys(result,"ConsoleVariables",{
      {"r.AsyncPipelineCompile","1"},
      {"r.ShaderPipelineCache.Enabled","1"},
      {"r.ShaderPipelineCache.StartupMode","2"},
      {"bAllowAsynchronousShaderCompiling","True"},
      {"bAllowCompilingThroughWorkers","True"}
    });
    result=UpdateExistingKeys(result,"/Script/Engine.RendererSettings",{
      {"r.AsyncPipelineCompile","1"},
      {"r.ShaderPipelineCache.Enabled","1"},
      {"r.ShaderPipelineCache.StartupMode","2"}
    });
  }
  if(tweaks.write_disable_gpu_crash_diagnostics) {
    std::vector<CVar> disabled;
    for(const auto* key:kGpuCrashDiagnosticKeys)
      disabled.push_back({key,"0"});
    // Preserve existing section layout but prevent older INI overrides from
    // undoing the selected values. Do not create extra override sections.
    result=UpdateExistingKeys(result,"ConsoleVariables",disabled);
    result=UpdateExistingKeys(result,"/Script/Engine.RendererSettings",disabled);
  }
  if(tweaks.write_parallel_experimental) {
    std::vector<CVar> enabled;
    enabled.reserve(kParallelExperimentalCount);
    for(const auto* key:kParallelExperimentalKeys)
      enabled.push_back({key,"1"});
    // Only update an override if the key is already present in that section.
    result=UpdateExistingKeys(result,"ConsoleVariables",enabled);
    result=UpdateExistingKeys(result,"/Script/Engine.RendererSettings",enabled);
  }
  return ModifyGraphicsEffectsIni(result,tweaks);
}
} // namespace ueopt::ini
