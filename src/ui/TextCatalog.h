#pragma once

#include <filesystem>
#include <initializer_list>
#include <string>
#include <unordered_map>
#include <vector>

namespace ueopt {

// UTF-8 catalog for user-facing interface strings. The JSON file is a flat
// object of string keys and string values; programmatic IDs and INI keys are
// deliberately kept out of this catalog.
class TextCatalog {
public:
  bool Load(const std::filesystem::path& file, std::string* error = nullptr);
  bool LoadContent(const std::string& json, std::string* error = nullptr);
  std::string Get(const std::string& key, const std::string& fallback = {}) const;
  // Replace positional {0}, {1}, ... arguments in one pass. Caller values
  // are treated as text, so braces inside paths/errors are left untouched.
  std::string Format(const std::string& key,
                     std::initializer_list<std::string> args) const;
  std::string Format(const std::string& key,
                     const std::vector<std::string>& args) const;
  // Replace {{key}} markers in an RML template, escaping the value as markup.
  // Unknown keys are left visible so an incomplete translation can be found.
  std::string ExpandRml(const std::string& source) const;
  bool Contains(const std::string& key) const;
private:
  std::unordered_map<std::string, std::string> entries_;
};

// Shared catalog initialized once at startup. Before loading (e.g. in
// standalone markup tests), translations return the supplied Spanish fallback.
TextCatalog& Strings();
std::string Text(const char* key);
std::string Textf(const char* key, std::initializer_list<std::string> args);
std::string Tr(const char* key, const char* fallback);
// For text concatenated into dynamic RML. Escapes JSON characters as markup.
std::string TrRml(const std::string& key);

} // namespace ueopt
