#pragma once
#include "GameConfigDiscovery.h"

namespace ueopt::game_scan {
void Collect(const std::filesystem::path& path,const char* category,
             const char* source,std::set<std::filesystem::path>& seen,
             std::vector<Config>& configs);
int CandidateScore(const std::string& folder,const std::vector<std::string>& names);
} // namespace ueopt::game_scan
