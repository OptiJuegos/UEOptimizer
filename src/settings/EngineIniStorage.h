#pragma once
#include <cstdint>
#include <filesystem>
#include <string>

namespace ueopt::settings_file {
inline constexpr std::uintmax_t kMaxIni = 8u * 1024u * 1024u;
inline constexpr std::uintmax_t kMaxPreset = 64u * 1024u;

bool Fail(std::string* error,const std::string& why);
void Success(std::string* error);
bool IsNamed(const std::filesystem::path& path,const char* name);
bool Inspect(const std::filesystem::path& path,bool& exists,std::string* error);
bool ReadFile(const std::filesystem::path& path,std::uintmax_t limit,
              std::string& bytes,std::string* error);
bool ValidEncoding(const std::string& bytes,std::string* error);
bool EnsureFolder(const std::filesystem::path& path,std::string* error);
bool WriteAtomic(const std::filesystem::path& destination,
                 const std::string& bytes,std::string* error);
bool ValidEnginePath(const std::filesystem::path& path,std::string* error);
bool WriteWithEngineBackup(const std::filesystem::path& ini,
                           const std::string& original,const std::string& edited,
                           bool present,std::string* error);
} // namespace ueopt::settings_file
