#pragma once
#include "UE3Settings.h"
#include <map>
#include <string>
#include <utility>

namespace ueopt::ue3_settings {
using TextureLimits=std::map<std::string,std::pair<int,int>>;
bool Fail(std::string* error,const std::string& message);
void Ok(std::string* error);
TextureLimits OriginalTextureLimits(const std::filesystem::path& ini);
bool Transform(const std::filesystem::path& ini,const std::string& original,
               const UE3Options& options,std::string& edited,
               std::string& changes,std::string* error);
} // namespace ueopt::ue3_settings
