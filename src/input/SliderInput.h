#pragma once
#include "settings/ue3/UE3Settings.h"
#include <array>
#include <string>
#include <utility>

namespace ueopt {
struct SliderBounds {
  float left=0;
  float top=0;
  float width=0;
  float height=0;
};

// Match the existing inclusive RmlUi hit test (offset width/height), not the
// smaller client rectangle that is used for slider value calculations.
bool SliderContains(const SliderBounds& bounds,int x,int y);
float SliderFraction(int x,float left,float client_width);
std::string TweakTrackId(int index);

// Pure calculations: caller validates the RmlUi element/client width and
// performs the actual update, dirty region and Win32 mouse capture.
std::pair<int,int> DisplayResolutionAt(float fraction);
int ScreenPercentageAt(float fraction);

// Input model for UE3's sliders. Index 12 is global texture MaxLODSize,
// not the DynamicLights key. Returns false when selection did not change.
// Availability and RmlUi checks remain in the caller.
bool UpdateUE3SliderFromFraction(UE3Options& options,
    const UE3Values& detected,const UE3TextureLODInfo& lod_info,
    int index,float fraction);
}
