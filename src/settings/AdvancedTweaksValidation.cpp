#include "OptimizerSettings.h"
#include "EngineIniStorage.h"
#include "settings/modern/GraphicsEffects.h"
#include <cmath>

namespace ueopt {
using settings_file::Fail;
using settings_file::Success;

bool ValidateAdvancedTweaks(const AdvancedTweaks& s,std::string* error) {
  if(s.logging < -1 || s.logging > 2)
    return Fail(error,"Nivel de logging invalido.");
  for(const int v:s.performance)
    if(v!=-1 && v!=0)
      return Fail(error,"Modo de tweak invalido.");
  if(s.write_view_distance && std::find(kViewDistanceChoices.begin(),kViewDistanceChoices.end(),
      s.view_distance_percent)==kViewDistanceChoices.end())
    return Fail(error,"Distancia de vision: 2% o de 5% a 150% (pasos de 5%).");
  if(s.write_shadow_resolution && std::find(kShadowResolutionChoices.begin(),
      kShadowResolutionChoices.end(),s.shadow_resolution)==kShadowResolutionChoices.end())
    return Fail(error,"Resolucion de sombras no admitida por el control.");
  if(s.write_anti_aliasing && s.anti_aliasing_method!=0 &&
     s.anti_aliasing_method!=1 && s.anti_aliasing_method!=2 &&
     s.anti_aliasing_method!=4)
    return Fail(error,"Antialiasing: selecciona desactivado (0), FXAA (1), TAA (2) o TSR (4).");
  if(s.write_particle_spawn && (s.particle_spawn_percent<0 ||
      s.particle_spawn_percent>100 || s.particle_spawn_percent%5!=0))
    return Fail(error,"Particulas: tasa fuera de 0 a 100% (pasos de 5%).");
  if(s.write_volumetric_fog && (s.volumetric_fog<0 || s.volumetric_fog>32))
    return Fail(error,"Valor invalido de niebla volumetrica.");
  if(s.write_depth_of_field && (s.depth_of_field_quality<0 ||
      s.depth_of_field_quality>4))
    return Fail(error,"Valor invalido de profundidad de campo.");
  if(s.write_max_anisotropy && s.max_anisotropy!=1 && s.max_anisotropy!=2 &&
     s.max_anisotropy!=4 && s.max_anisotropy!=8 && s.max_anisotropy!=16)
    return Fail(error,"Filtrado anisotropico no admitido: elige 1, 2, 4, 8 o 16.");
  if(s.write_lens_flare && (s.lens_flare_quality<0 || s.lens_flare_quality>3))
    return Fail(error,"Calidad de destellos de lente fuera de rango.");
  if(s.write_light_shafts && s.light_shaft_quality!=0 && s.light_shaft_quality!=1)
    return Fail(error,"Rayos de luz: solo desactivados (0) o activados (1).");
  if(s.write_chromatic_aberration && (s.chromatic_aberration_quality<0 ||
       s.chromatic_aberration_quality>1))
    return Fail(error,"Aberracion cromatica: solo 0 o 1.");
  if(s.write_pso_cache && s.pso_cache_enabled!=0 && s.pso_cache_enabled!=1)
    return Fail(error,"Cache PSO: solo activada (1) o desactivada (0).");
  if(s.write_pso_startup_mode && s.pso_startup_mode!=2)
    return Fail(error,"Compilacion PSO: solo se permite el modo segundo plano (2).");
  if(s.write_async_loading_limit &&
     (!std::isfinite(s.async_loading_limit_ms) || s.async_loading_limit_ms<1.0 ||
      s.async_loading_limit_ms>10.0 ||
      std::floor(s.async_loading_limit_ms)!=s.async_loading_limit_ms))
    return Fail(error,"Carga asincrona: limite de 1 a 10 ms, en pasos de 1 ms.");
  if(s.write_texture_update_frames &&
     (s.texture_update_frames<1 || s.texture_update_frames>15))
    return Fail(error,"Actualizacion de texturas: selecciona de 1 a 15 fotogramas.");
  if(s.write_pso_background_batch_size &&
     (s.pso_background_batch_size<1 || s.pso_background_batch_size>32))
    return Fail(error,"PSO en segundo plano: selecciona de 1 a 32 por lote.");
  if(s.write_texture_pool && s.texture_pool_mb!=256 &&
     s.texture_pool_mb!=512 && s.texture_pool_mb!=1024 &&
     s.texture_pool_mb!=2048 && s.texture_pool_mb!=4096)
    return Fail(error,"Pool de texturas: selecciona 256, 512, 1024, 2048 o 4096 MB.");
  if(s.write_texture_mip_bias &&
     (s.texture_mip_bias<0 || s.texture_mip_bias>10))
    return Fail(error,"MipBias: selecciona de 0 a 10.");
  const auto valid_density=[](int p){return p==0 || p==50 || p==75 || p==100;};
  if(s.write_grass_density && !valid_density(s.grass_density_percent))
    return Fail(error,"Densidad de hierba: elige 0, 50, 75 o 100%.");
  if(s.write_foliage_density && std::find(kFoliageDensityChoices.begin(),
      kFoliageDensityChoices.end(),s.foliage_density_percent)==kFoliageDensityChoices.end())
    return Fail(error,"Densidad de follaje: elige 0, 10, 50, 75 o 100%.");
  if(s.write_film_grain && s.film_grain!=0 && s.film_grain!=1)
    return Fail(error,"Grano cinematografico: elige desactivar (0) o activar (1).");
  if(s.write_sharpen && (s.sharpen_tenths<0 || s.sharpen_tenths>20))
    return Fail(error,"Nitidez: elige de 0.0 a 2.0 en pasos de 0.1.");
  if(s.write_fog_grid && s.fog_grid_pixel_size!=8 &&
     s.fog_grid_pixel_size!=16 && s.fog_grid_pixel_size!=32 &&
     s.fog_grid_pixel_size!=64)
    return Fail(error,"Niebla volumetrica: selecciona 8, 16, 32 o 64 px.");
  if(s.write_nanite_pixels && (s.nanite_pixels_per_edge_tenths<5 ||
     s.nanite_pixels_per_edge_tenths>40 || s.nanite_pixels_per_edge_tenths%5!=0))
    return Fail(error,"Nanite: selecciona de 0.5 a 4.0 px por borde, en pasos de 0.5.");
  if(s.write_pso_batch_size && (s.pso_batch_size<1 || s.pso_batch_size>64))
    return Fail(error,"PSO por lote rapido: selecciona de 1 a 64.");
  if(s.write_pso_batch_time && (s.pso_batch_time_ms<1 || s.pso_batch_time_ms>32))
    return Fail(error,"PSO: presupuesto de 1 a 32 ms.");
  for(size_t i=0;i<kStreamingExtraKeys.size();++i)
    if(s.write_streaming_extras[i] && s.streaming_extras[i]!=0 &&
       s.streaming_extras[i]!=1)
      return Fail(error,"Streaming: selecciona Conservar, Desactivado (0) o Activado (1).");
  for(const int choice:s.graphic_effect_choices)
    if(choice<-1 || choice>1)
      return Fail(error,"Efectos graficos: selecciona Conservar, Reducir o Activar.");
  for(size_t i=0;i<kGraphicsQualityOptions.size();++i) {
    const int choice=s.graphic_quality_choices[i];
    if(choice<-1 || choice>=int(kGraphicsQualityOptions[i].values.size()) ||
       (choice>=0 && !kGraphicsQualityOptions[i].values[size_t(choice)]))
      return Fail(error,"Calidad grafica: selecciona un valor disponible o Conservar.");
  }
  Success(error);return true;
}
} // namespace ueopt
