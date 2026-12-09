#pragma once
#include "settings/DisplaySettings.h"
#include "settings/OptimizerSettings.h"
#include <string>

namespace ueopt {
// Return true for a recognized quality action, including selecting an already
// selected level. Refresh/dirty flags stay with the caller.
bool ApplyQualityClick(DisplaySettings& display,const std::string& id);

// Only transforms the five graphical on/off controls; does not change the
// active preset label or flag the profile as modified.
bool ApplyGraphicsToggle(OptimizationSettings& graphics,const std::string& id);

// Applies graphics and scalability as one preset. Other display controls
// FPS, VSync and dynamic resolution stay as the user selected. Ultra switches
// borderless to fullscreen so the lower output resolution can take effect.
// Non-Ultra presets restore the resolution detected when the game was loaded.
void ApplyVisualPreset(OptimizationPreset preset,
                       const DisplaySettings& detected_display,
                       OptimizationSettings& graphics,DisplaySettings& display);

enum class DisplayClickResult {Unhandled, Changed, KeepRhi, ForceDx11};
// RHI selection does not make DisplaySettings dirty. The caller refreshes RmlUi
// and shows the appropriate message based on the returned action.
DisplayClickResult ApplyDisplayClick(DisplaySettings& display,bool& force_dx11,
                                    const std::string& id);
}
