#include "UE3Settings.h"
#include "UE3IniDocument.h"

namespace ueopt {
using ue3_ini::BoolIndex;

bool SelectUE3VisualPreset(UE3Options& options,const UE3Values& detected,
                           const UE3Presence& available,UE3VisualPreset preset,
                           int native_width,int native_height) {
  // Ordered as kUE3Keys. -1 means this control must remain untouched.
  constexpr std::array<std::array<int,3>,kUE3Keys.size()> values{{
    {{0,1,1}},       // DynamicShadows
    {{0,0,1}},       // MotionBlur
    {{0,1,1}},       // Bloom
    {{0,0,1}},       // AmbientOcclusion
    {{0,1,1}},       // bAllowPostprocessFXAA
    {{0,0,1}},       // bAllowLightShafts
    {{65,85,100}},   // ScreenPercentage
    {{1,4,16}},      // MaxAnisotropy
    {{0,0,1}},       // DepthOfField
    {{0,1,1}},       // Distortion
    {{-1,-1,-1}},    // ResX
    {{-1,-1,-1}},    // ResY
    {{-1,-1,-1}},    // DynamicLights: avoid breaking scene illumination
    {{0,0,1}},       // bAllowHighQualityMaterials
    {{3,1,0}},       // ParticleLODBias
    {{0,1,1}},       // SpeedTreeLeaves
    {{0,1,1}},       // StaticDecals
    {{0,0,1}},       // LensFlares
    {{0,1,1}},       // FogVolumes
    {{0,1,1}},       // DynamicDecals
    {{0,0,1}},       // LightEnvironmentShadows
    {{0,1,2}},       // DetailMode
    {{750,1000,1000}}, // MaxDrawDistanceScale (fixed-point x1000)
    {{256,1024,2048}}, // MaxShadowResolution
    {{256,1024,2048}}, // MaxWholeSceneDominantShadowResolution
    {{-1,-1,-1}},     // AllowRadialBlur: manual only
    {{-1,-1,-1}},     // bAllowPostprocessMLAA
    {{-1,-1,-1}},     // bAllowTemporalAA
    {{-1,-1,-1}},     // bAllowSeparateTranslucency
    {{-1,-1,-1}},     // UnbatchedDecals
    {{-1,-1,-1}},     // SpeedTreeFronds
    {{-1,-1,-1}},     // AllowSubsurfaceScattering
    {{-1,-1,-1}},     // AllowImageReflections
    {{-1,-1,-1}},     // AllowImageReflectionShadowing
    {{-1,-1,-1}},     // bAllowWholeSceneDominantShadows
    {{-1,-1,-1}},     // bAllowDetailShadows: manual only
    {{-1,-1,-1}},     // bAllowTranslucency
    {{-1,-1,-1}},     // bAllowParticleShadows
    {{-1,-1,-1}},     // CompositeDynamicLights
    {{-1,-1,-1}},     // AdvancedDepthOfField
    {{-1,-1,-1}},     // bAllowPostProcessing
    {{-1,-1,-1}}      // FilteredDistortion
  }};
  const size_t column=static_cast<size_t>(preset);
  if(column>=3)return false;
  bool supported=false;
  auto proposed=options;
  for(size_t i=0;i<values.size();++i) {
    const int target=values[i][column];
    if(target<0)continue;
    const int current=detected[i];
    if(!available[i] || current<0) {
      proposed.chosen[i]=-1;
      continue;
    }
    supported=true;
    proposed.chosen[i]=target==current?-1:target;
  }
  if(preset==UE3VisualPreset::Quality && available[10] && available[11] &&
     detected[10]>=640 && detected[11]>=480) {
    // Drop a previously staged low resolution when switching to Quality.
    proposed.chosen[10]=-1;
    proposed.chosen[11]=-1;
    if(native_width>=640 && native_width<=7680 &&
       native_height>=480 && native_height<=4320 &&
       detected[10]<=native_width && detected[11]<=native_height &&
       (detected[10]<native_width || detected[11]<native_height)) {
      // The writer validates ResX and ResY as an inseparable pair.
      proposed.chosen[10]=native_width;
      proposed.chosen[11]=native_height;
    }
  }
  if(supported)options=proposed;
  return supported;
}
bool SetUE3BooleanOption(UE3Options& options,
                         const UE3Values& detected,
                         const UE3Presence& available,
                         size_t index,bool enabled) {
  if(index>=kUE3Keys.size() || !available[index] || !BoolIndex(int(index)) ||
     (detected[index]!=0 && detected[index]!=1))return false;
  const int wanted=enabled?1:0;
  options.chosen[index]=wanted==detected[index]?-1:wanted;
  return true;
}
bool SetUE3Resolution(UE3Options& options,
                      const UE3Values& detected,
                      const UE3Presence& available,
                      int width,int height) {
  if(!available[10] || !available[11] || detected[10]<0 || detected[11]<0 ||
     width<640 || width>7680 || height<480 || height>4320)return false;
  const int actual_width=options.chosen[10]>=0?options.chosen[10]:detected[10];
  const int actual_height=options.chosen[11]>=0?options.chosen[11]:detected[11];
  if(actual_width==width && actual_height==height)return false;
  const bool original=width==detected[10] && height==detected[11];
  options.chosen[10]=original?-1:width;
  options.chosen[11]=original?-1:height;
  return true;
}
bool SetUE3Fullscreen(UE3Options& options,int detected,bool available,bool enabled) {
  if(!available || (detected!=0 && detected!=1))return false;
  const int selected=enabled?1:0;
  const int current=options.fullscreen>=0?options.fullscreen:detected;
  if(current==selected)return false;
  options.fullscreen=selected==detected?-1:selected;
  return true;
}
void DiscardUnavailableUE3Options(UE3Options& options,
                                  const UE3Presence& available,
                                  bool texture_lod_available) {
  for(size_t i=0;i<available.size();++i)
    if(!available[i])options.chosen[i]=-1;
  if(!available[10] || !available[11]) {
    options.chosen[10]=-1;
    options.chosen[11]=-1;
  }
  if(!texture_lod_available)options.texture_max_lod=-1;
}
} // namespace ueopt
