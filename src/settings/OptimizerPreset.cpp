#include "OptimizerSettings.h"
#include "EngineIniStorage.h"
#include "IniDocument.h"
#include <array>
#include <map>
#include <string>
#include <utility>

namespace ueopt {
namespace fs=std::filesystem;
using ini::Lower;
using ini::Trim;
using ini::Split;
using ini::ParseInt;
using settings_file::kMaxPreset;
using settings_file::Fail;
using settings_file::Success;
using settings_file::ReadFile;
using settings_file::WriteAtomic;

OptimizationSettings PresetSettings(OptimizationPreset preset) {
  switch (preset) {
    case OptimizationPreset::Ultra: return {false, false, false, false, false, 65};
    case OptimizationPreset::Quality: return {true, true, true, true, true, 100};
    case OptimizationPreset::Balanced:
    default: return {true, false, true, true, true, 85};
  }
}
bool ValidateSettings(const OptimizationSettings& s, std::string* error) {
  if (s.screen_percentage < 50 || s.screen_percentage > 100)
    return Fail(error, "La resolucion interna debe estar entre 50% y 100%.");
  Success(error);
  return true;
}
bool SavePreset(const fs::path& path, const OptimizationSettings& settings,
                std::string* error) {
  if (!ValidateSettings(settings, error)) return false;
  std::string data = "UEOptimizerPreset=1\n";
  for (const auto& field : std::array<std::pair<const char*, bool>, 5>{{
         {"shadows", settings.shadows}, {"motion_blur", settings.motion_blur},
         {"bloom", settings.bloom}, {"ambient_occlusion", settings.ambient_occlusion},
         {"reflections", settings.reflections}}})
    data += std::string(field.first) + "=" + (field.second ? "1\n" : "0\n");
  data += "screen_percentage=" + std::to_string(settings.screen_percentage) + "\n";
  if (!WriteAtomic(path, data, error)) return false;
  Success(error);
  return true;
}
bool LoadPreset(const fs::path& path, OptimizationSettings& settings, std::string* error) {
  std::string data;
  if (!ReadFile(path, kMaxPreset, data, error)) return false;
  std::map<std::string, std::string> fields;
  for (const auto& line : Split(data)) {
    const auto trimmed = Trim(line.text);
    if (trimmed.empty() || trimmed.front() == '#' || trimmed.front() == ';') continue;
    const auto equals = trimmed.find('=');
    if (equals == std::string::npos) return Fail(error, "Formato del preset invalido.");
    const auto key = Lower(Trim(trimmed.substr(0, equals)));
    if (fields.count(key)) return Fail(error, "El preset tiene claves repetidas.");
    fields.emplace(key, Trim(trimmed.substr(equals + 1)));
  }
  if (fields.size() != 7 || fields.find("ueoptimizerpreset") == fields.end() ||
      fields.at("ueoptimizerpreset") != "1")
    return Fail(error, "Preset incompleto o version desconocida.");
  OptimizationSettings result;
  for (const auto& entry : std::array<std::pair<const char*, bool*>, 5>{{
         {"shadows", &result.shadows}, {"motion_blur", &result.motion_blur},
         {"bloom", &result.bloom}, {"ambient_occlusion", &result.ambient_occlusion},
         {"reflections", &result.reflections}}}) {
    const auto it = fields.find(entry.first);
    if (it == fields.end() || (it->second != "0" && it->second != "1"))
      return Fail(error, "El preset tiene interruptores invalidos.");
    *entry.second = it->second == "1";
  }
  const auto percentage = fields.find("screen_percentage");
  if (percentage == fields.end() ||
      !ParseInt(percentage->second, result.screen_percentage) ||
      !ValidateSettings(result, error))
    return Fail(error, "Porcentaje del preset invalido (50-100).");
  settings = result;
  Success(error);
  return true;
}
} // namespace ueopt
