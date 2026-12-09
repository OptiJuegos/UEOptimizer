#pragma once
#include "GameScanner.h"
#include <set>
#include <string>
#include <vector>

namespace ueopt::game_scan {
std::string Lower(std::string value);
bool IsFile(const std::filesystem::path& path);
bool IsDir(const std::filesystem::path& path);
void CheckConfig(const std::filesystem::path& base,const char* source,
                 std::set<std::filesystem::path>& seen,std::vector<Config>& configs);
void CheckUE3Folder(const std::filesystem::path& root,const char* source,
                    std::set<std::filesystem::path>& seen,std::vector<Config>& configs);
// Search nearby installation subdirectories, not other games in a library or
// arbitrary user directories. Supports both classic UE3 and modern layouts.
void DiscoverInstalledConfigs(const std::filesystem::path& root,bool include_ue3,
                              std::set<std::filesystem::path>& seen,
                              std::vector<Config>& configs);
void DiscoverUE3Documents(const std::vector<std::string>& names,
                          std::set<std::filesystem::path>& seen,
                          std::vector<Config>& configs,
                          const std::filesystem::path& documents_override);
void DiscoverLocalConfigs(const std::filesystem::path& local,
                          const std::vector<std::string>& names,
                          std::set<std::filesystem::path>& seen,
                          std::vector<Config>& configs);
void InspectManualFolder(const std::filesystem::path& selected,
                         std::set<std::filesystem::path>& seen,
                         std::vector<Config>& configs);
} // namespace ueopt::game_scan
