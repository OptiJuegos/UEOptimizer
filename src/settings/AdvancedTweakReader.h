#pragma once
#include "OptimizerSettings.h"
#include <string>

namespace ueopt::ini {
// Parse an already validated Engine.ini buffer. No filesystem access.
// The detected state never requests writes; opt-in is managed by UI actions.
void ParseAdvancedTweaks(const std::string& contents, AdvancedTweaks& tweaks);
}
