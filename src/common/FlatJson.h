#pragma once
#include <filesystem>
#include <string>
#include <unordered_map>

namespace ueopt {
// Parse UTF-8 JSON already loaded into memory (e.g. a Qt compiled resource).
// The same limits and validation are used for files and embedded content.
bool LoadFlatJsonContent(const std::string& bytes,
                         std::unordered_map<std::string,std::string>& entries,
                         std::string* error=nullptr);
bool LoadFlatJson(const std::filesystem::path& file,
                  std::unordered_map<std::string,std::string>& entries,
                  std::string* error=nullptr);
}
