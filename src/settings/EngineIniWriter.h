#pragma once
#include "OptimizerSettings.h"
#include <string>

namespace ueopt::ini {
// Compose selected graphics settings and advanced CVars in memory.
// File validation, atomic saving and restoration remain in OptimizerSettings.
std::string ModifyIni(const std::string& original,
                      const OptimizationSettings& settings);
std::string ModifyAdvancedIni(const std::string& original,
                              const AdvancedTweaks& tweaks);
}
