#include "SettingsActions.h"
#include <algorithm>
#include <cmath>

namespace ueopt {
bool ApplyQualityClick(DisplaySettings& display,const std::string& id) {
  if(id=="quality-preset-low") {
    display.quality.fill(0);
    return true;
  }
  if(id=="quality-preset-medium") {
    display.quality.fill(1);
    return true;
  }
  if(id=="quality-preset-high") {
    display.quality.fill(3);
    return true;
  }
  if(id.rfind("quality-",0)!=0) return false;
  for(size_t group=0;group<kScalabilityKeys.size();++group) {
    const std::string prefix="quality-"+std::to_string(group)+"-";
    for(int level=0;level<4;++level) {
      if(id==prefix+std::to_string(level)) {
        display.quality[group]=level;
        return true;
      }
    }
  }
  return false;
}

bool ApplyGraphicsToggle(OptimizationSettings& settings,const std::string& id) {
  if(id=="toggle-shadows") {
    settings.shadows=!settings.shadows;
    settings.write_graphics[kGraphicsShadows]=true;
    return true;
  }
  if(id=="toggle-motion") {
    settings.motion_blur=!settings.motion_blur;
    settings.write_graphics[kGraphicsMotionBlur]=true;
    return true;
  }
  if(id=="toggle-bloom") {
    settings.bloom=!settings.bloom;
    settings.write_graphics[kGraphicsBloom]=true;
    return true;
  }
  if(id=="toggle-ao") {
    settings.ambient_occlusion=!settings.ambient_occlusion;
    settings.write_graphics[kGraphicsAmbientOcclusion]=true;
    return true;
  }
  if(id=="toggle-reflections") {
    settings.reflections=!settings.reflections;
    settings.write_graphics[kGraphicsReflections]=true;
    return true;
  }
  return false;
}

namespace {
std::pair<int,int> UltraOutputResolution(int width,int height) {
  // Do not increase an already-low resolution. Preserve the game's aspect
  // ratio, and prefer common output sizes when the ratio matches.
  const double aspect=static_cast<double>(width)/std::max(1,height);
  if(aspect>1.70 && aspect<1.85 && width>=1280 && height>=720)
    return {1280,720};
  if(aspect>1.55 && aspect<1.66 && width>=1280 && height>=800)
    return {1280,800};
  if(aspect>1.30 && aspect<1.37 && width>=1024 && height>=768)
    return {1024,768};
  const int max_height=aspect>=1.70?720:800;
  // Very wide or portrait screens cannot fit a 1280-wide/800-high cap while
  // keeping UEOptimizer's minimum supported output dimensions (640x480).
  const double desired=std::min({1.,1280./width,static_cast<double>(max_height)/height});
  const double valid_minimum=std::max(640./width,480./height);
  const double scale=std::min(1.,std::max(desired,valid_minimum));
  const auto even=[](double value){return std::max(2,2*static_cast<int>(std::lround(value/2)));};
  return {even(width*scale),even(height*scale)};
}
}

void ApplyVisualPreset(OptimizationPreset preset,
                       const DisplaySettings& detected_display,
                       OptimizationSettings& graphics,DisplaySettings& display) {
  graphics=PresetSettings(preset);
  display.quality.fill(preset==OptimizationPreset::Ultra?0:
                       preset==OptimizationPreset::Balanced?1:3);
  display.resolution_quality=graphics.screen_percentage;
  if(preset==OptimizationPreset::Ultra) {
    const auto resolution=UltraOutputResolution(display.width,display.height);
    display.width=resolution.first;
    display.height=resolution.second;
    // Borderless often uses the monitor's desktop resolution regardless of
    // ResolutionSizeX/Y. Keep an explicitly windowed game windowed.
    if(display.fullscreen_mode==1) display.fullscreen_mode=0;
  } else {
    display.width=detected_display.width;
    display.height=detected_display.height;
    display.fullscreen_mode=detected_display.fullscreen_mode;
  }
}

DisplayClickResult ApplyDisplayClick(DisplaySettings& settings,bool& force_dx11,
                                    const std::string& id) {
  if(id=="mode-fullscreen") {settings.fullscreen_mode=0;return DisplayClickResult::Changed;}
  if(id=="mode-borderless") {settings.fullscreen_mode=1;return DisplayClickResult::Changed;}
  if(id=="mode-windowed") {settings.fullscreen_mode=2;return DisplayClickResult::Changed;}
  if(id=="toggle-vsync") {settings.vsync=!settings.vsync;return DisplayClickResult::Changed;}
  if(id=="toggle-dynamic") {settings.dynamic_resolution=!settings.dynamic_resolution;return DisplayClickResult::Changed;}
  if(id=="fps-0") {settings.fps_limit=0;return DisplayClickResult::Changed;}
  if(id=="fps-30") {settings.fps_limit=30;return DisplayClickResult::Changed;}
  if(id=="fps-60") {settings.fps_limit=60;return DisplayClickResult::Changed;}
  if(id=="fps-120") {settings.fps_limit=120;return DisplayClickResult::Changed;}
  if(id=="fps-144") {settings.fps_limit=144;return DisplayClickResult::Changed;}
  if(id=="fps-240") {settings.fps_limit=240;return DisplayClickResult::Changed;}
  if(id=="rhi-keep") {
    force_dx11=false;
    return DisplayClickResult::KeepRhi;
  }
  if(id=="rhi-dx11") {
    force_dx11=true;
    return DisplayClickResult::ForceDx11;
  }
  return DisplayClickResult::Unhandled;
}
}
