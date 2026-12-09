#pragma once
#include <filesystem>
#include <string>

namespace ueopt::display_storage {
bool Fail(std::string* error,const std::string& message);
void Clear(std::string* error);
bool ReadBytes(const std::filesystem::path& file,std::string& bytes,std::string* error);
bool ValidDestination(const std::filesystem::path& ini,std::string* error);
bool SaveEditedIni(const std::filesystem::path& ini,const std::string& original,
                   const std::string& edited,bool exists,std::string* error);
} // namespace ueopt::display_storage
