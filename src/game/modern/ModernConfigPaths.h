#pragma once
#include "game/GameScanner.h"
#include <algorithm>
#include <cctype>
#include <string>

namespace ueopt::modern_config {
namespace fs=std::filesystem;
inline std::string Name(const fs::path& path) {
  auto name=path.filename().u8string();
  std::transform(name.begin(),name.end(),name.begin(),
    [](unsigned char ch){return char(std::tolower(ch));});
  return name;
}
inline bool RuntimeIni(const fs::path& path) {
  const auto name=Name(path);
  return name=="engine.ini" || name=="gameusersettings.ini" ||
         name=="scalability.ini";
}
inline bool SavedConfigRoot(const fs::path& folder) {
  return Name(folder)=="config" && Name(folder.parent_path())=="saved";
}
inline bool RuntimeFolder(const fs::path& folder) {
  return SavedConfigRoot(folder) || SavedConfigRoot(folder.parent_path());
}
inline int PlatformPriority(const fs::path& folder) {
  const auto name=Name(folder);
  if(name=="windowsnoeditor")return 40;
  if(name=="windows")return 30;
  if(name=="pc")return 25;
  if(name=="windowsclient")return 20;
  if(name=="windowsgdk")return 10;
  return 5;
}

// Resolve one runtime directory for both writers. An explicit selection
// takes precedence, including nonstandard folder names. Never treat
// project defaults as saved user settings or mix two platform directories.
inline fs::path SelectFolder(const ScanResult& scan) {
  fs::path best;
  int best_score=-1;
  for(const auto& config:scan.configs) {
    if(config.path.empty() || !RuntimeIni(config.path) ||
       config.source=="Predeterminado")continue;
    const auto folder=config.path.parent_path();
    if(folder.empty())continue;
    const bool manual=config.source=="Seleccion manual";
    if(!manual && !RuntimeFolder(folder))continue;
    const int source=manual?200:config.source=="LocalAppData"?100:0;
    const int score=source+PlatformPriority(folder);
    if(score>best_score) {
      best_score=score;
      best=folder;
    }
  }
  return best;
}
} // namespace ueopt::modern_config
