#pragma once
#include "settings/OptimizerSettings.h"
#include "engine/EngineDetector.h"
#include <algorithm>
#include <array>
#include <cstdlib>
#include <string>
#include <tuple>

namespace ueopt {
struct GraphicsEffect {
  const char* slug;
  const char* cvar;
  const char* reduced_value;
  const char* enabled_value;
  int group;
  bool experimental;
  bool ue5_only;
  bool ue4_only=false;
};
// Groups: postprocessing (0), lighting (1), environment (2), experimental (3).
inline constexpr std::array<GraphicsEffect,21> kGraphicsEffects{{
  {"contact-shadows","r.ContactShadows","0","1",1,false,false},
  {"fog","r.Fog","0","1",2,false,false},
  {"eye-adaptation","r.EyeAdaptationQuality","0","2",0,false,false},
  {"refraction","r.RefractionQuality","0","2",0,false,false},
  {"distortion","r.DisableDistortion","1","0",0,false,false},
  {"particle-lights","r.ParticleLightQuality","0","2",1,false,false},
  {"light-functions","r.LightFunctionQuality","0","2",1,false,false},
  {"sss","r.SSS.Scale","0","1",3,true,false},
  {"distance-field-ao","r.DistanceFieldAO","0","1",1,false,false},
  {"tonemapper","r.Tonemapper.Quality","0","5",3,true,false},
  {"detail-mode","r.DetailMode","0","3",3,true,false},
  {"sky-atmosphere","r.SkyAtmosphere","0","1",3,true,false},
  {"cloud-shadows","r.VolumetricCloud.ShadowMap","0","1",3,true,true},
  {"cloud-ao","r.VolumetricCloud.SkyAO","0","1",3,true,true},
  {"volumetric-cloud","r.VolumetricCloud","0","1",2,false,false},
  {"sss-half-res","r.SSS.HalfRes","0","1",0,false,false},
  {"translucency-blur","r.TranslucencyVolumeBlur","0","1",0,false,false},
  {"atmospheric-fog","r.Atmosphere","0","1",2,false,false,true},
  {"reflection-environment","r.ReflectionEnvironment","0","1",0,false,false,false},
  {"lumen-reflections","r.Lumen.Reflections.Allow","0","1",3,true,true},
  {"lumen-translucency-reflections","r.Lumen.TranslucencyReflections.FrontLayer.Allow","0","1",3,true,true}
}};
struct GraphicsQualityOption {
  const char* slug;
  const char* cvar;
  std::array<const char*,11> values;
  int group;
  bool ue5_only=false;
  int default_choice=0;
};
inline constexpr std::array<GraphicsQualityOption,19> kGraphicsQualityOptions{{
  {"shadow-distance","r.Shadow.DistanceScale",{{"0.25","0.50","0.75","1.00","1.50","2.00"}},1},
  {"fxaa-quality","r.FXAA.Quality",{{"0","1","2","3","4","5"}},0},
  {"global-df-resolution","r.AOGlobalDFResolution",{{"64","128","256","512",nullptr,nullptr}},3},
  {"skeletal-lod-bias","r.SkeletalMeshLODBias",{{"0","1","2","3","4","5","6","7","8","9","10"}},3},
  {"particle-lod-bias","r.ParticleLODBias",{{"0","1","2","3","4","5","6","7","8","9","10"}},3},
  {"material-quality","r.MaterialQualityLevel",{{"0","2","1"}},3},
  {"translucency-resolution","r.TranslucencyLightingVolumeDim",{{"24","32","48","64"}},0},
  {"dynamic-gi","r.DynamicGlobalIlluminationMethod",{{"0","1","2"}},3,true,1},
  {"reflection-method","r.ReflectionMethod",{{"0","1","2"}},3,true,1},
  {"sss-quality","r.SSS.Quality",{{"-1","0","1"}},0,false,1},
  {"mipmap-lod-bias","r.MipMapLODBias",{{"0","1","2","3","4","5","6","7","8","9","10"}},3,false,0},
  {"foliage-lod-distance","foliage.LODDistanceScale",{{"0.01","0.10","0.25","0.50","0.75","1.00"}},3,false,5},
  {"shadow-cascades","r.Shadow.CSM.MaxCascades",{{"0","1","2","3","4","5","6","7","8","9","10"}},1,false,4},
  {"streaming-boost","r.Streaming.Boost",{{"0","0.10","0.25","0.50","0.75","1.00"}},3,false,5},
  {"streaming-hidden-scale","r.Streaming.HiddenPrimitiveScale",{{"0","0.10","0.25","0.50","0.75","1.00"}},3,false,3},
  {"streaming-screen-limit","r.Streaming.MaxEffectiveScreenSize",{{"0","1","128","256","512","720","1080","1440","2160"}},3,false,0},
  {"foliage-force-lod","foliage.ForceLOD",{{"-1","0","1","2","3","4"}},3,false,0},
  {"streaming-all-mips","r.Streaming.UseAllMips",{{"0","1"}},3,false,0},
  {"texture-streaming","r.TextureStreaming",{{"0","1"}},3,false,1}
}};
inline constexpr size_t kFxaaQualityIndex=1;
inline bool GraphicsEffectIsOn(const GraphicsEffect& effect,int selected,
                               const std::string& detected) {
  if(selected>=0) return selected==1;
  if(detected.empty()) return true;
  char* end=nullptr;
  const double value=std::strtod(detected.c_str(),&end);
  return end==detected.c_str() || *end!='\0' ||
    value!=std::strtod(effect.reduced_value,nullptr);
}
static_assert(kGraphicsEffects.size()==
              std::tuple_size<decltype(AdvancedTweaks::graphic_effect_choices)>::value,
              "Graphics effect catalog and option storage must stay aligned.");
static_assert(kGraphicsQualityOptions.size()==
              std::tuple_size<decltype(AdvancedTweaks::graphic_quality_choices)>::value,
              "Graphics quality catalog and option storage must stay aligned.");

inline bool HasSelectedGraphicsEffects(const AdvancedTweaks& tweaks) {
  return std::any_of(tweaks.graphic_quality_choices.begin(),
                     tweaks.graphic_quality_choices.end(),
                     [](int choice){return choice!=-1;}) ||
    std::any_of(tweaks.graphic_effect_choices.begin(),
                     tweaks.graphic_effect_choices.end(),
                     [](int choice){return choice!=-1;});
}
inline bool GraphicsOptionsAvailable(UnrealGeneration generation) {
  return generation==UnrealGeneration::UE4 ||
    generation==UnrealGeneration::UE5 ||
    generation==UnrealGeneration::UE4OrUE5;
}
inline bool GraphicsEffectAvailable(const GraphicsEffect& effect,
                                    UnrealGeneration generation) {
  if(effect.ue4_only)return generation==UnrealGeneration::UE4;
  return generation==UnrealGeneration::UE5 ||
    (!effect.ue5_only && GraphicsOptionsAvailable(generation));
}
inline bool GraphicsQualityAvailable(const GraphicsQualityOption& option,
                                     UnrealGeneration generation) {
  return GraphicsOptionsAvailable(generation) &&
    (!option.ue5_only || generation==UnrealGeneration::UE5);
}
} // namespace ueopt

namespace ueopt::ini {
void ReadGraphicsEffects(const std::string& original,AdvancedTweaks& tweaks);
std::string ModifyGraphicsEffectsIni(const std::string& original,
                                     const AdvancedTweaks& tweaks);
} // namespace ueopt::ini
