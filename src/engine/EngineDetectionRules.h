#pragma once
#include "engine/EngineDetector.h"
#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

namespace ueopt {
struct EngineMarker {
  std::string signature;
  UnrealGeneration generation=UnrealGeneration::Unknown;
  int points=0;
  std::string description;
  bool extract_branch=false;
};
struct EngineDetectionRules {
  std::vector<EngineMarker> markers;
  std::unordered_map<std::string,std::string> entries;
  const std::string& Get(const char* key) const;
  std::string Format(const char* key,const std::string& parameter) const;
};
// A failed reload keeps the last valid rules. Before the initial successful
// load, the detector fails closed rather than inferring an engine.
bool LoadEngineDetectionRules(const std::filesystem::path& path,
                              std::string* error=nullptr);
bool LoadEngineDetectionRulesContent(const std::string& json,
                                     std::string* error=nullptr);
bool LoadEngineDetectionRulesFromExecutable(std::string* error=nullptr);
const EngineDetectionRules* ActiveEngineDetectionRules();
}
