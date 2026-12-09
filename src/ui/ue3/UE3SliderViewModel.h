#pragma once
#include "settings/ue3/UE3Settings.h"
#include <array>
#include <string>

namespace ueopt {
struct UE3SliderDisplay {
  int progress = 0;
  std::string text;
};

// Value and presentation calculations only; the caller manages RmlUi and
// redraw regions. Index 12 is the global MaxLODSize slider, not DynamicLights.
UE3SliderDisplay DescribeUE3Slider(int index,const UE3Options& options,
    const UE3Values& detected,int lod_detected,
    const UE3TextureLODInfo& lod_info);
}
