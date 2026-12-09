#pragma once
#include "engine/EngineDetector.h"
#include <filesystem>
#include <string>
#include <vector>
namespace ueopt {
struct Setting { std::string section, key, value; };
struct Config {
  std::filesystem::path path;
  std::string category, source;
  std::vector<Setting> settings;
};
struct ScanResult {
  std::filesystem::path executable;
  EngineDetection engine;
  std::string confidence = "unknown";
  std::vector<std::string> evidence, names;
  std::vector<Config> configs;
};
std::string Utf8(const std::filesystem::path& value);
ScanResult Scan(const std::filesystem::path& executable,
                const std::filesystem::path& manual_config_folder = {});
// Explicit Documents root is used by deterministic scanner tests; normal
// callers always discover the Windows Documents known folder automatically.
ScanResult Scan(const std::filesystem::path& executable,
                const std::filesystem::path& manual_config_folder,
                const std::filesystem::path& documents_override);
}
