#pragma once
#include <string>
#include <vector>

// Internal Engine.ini text model. Every transformation preserves the original
// line endings, comments, duplicate keys and unrelated sections.
namespace ueopt::ini {
struct Line {
  std::string text;
  std::string ending;
};
struct CVar {
  const char* name;
  std::string value;
};
std::string Lower(std::string text);
std::string Trim(const std::string& text);
std::vector<Line> Split(const std::string& bytes);
std::string Join(const std::vector<Line>& lines);
std::string Section(const std::string& line);
std::string Key(const std::string& line);
std::string Value(const std::string& line);
std::string ReplaceValue(const std::string& line, const std::string& value);
bool ParseInt(const std::string& text, int& value);
std::string UpdateSelectedKeys(const std::string& original,
                               const std::string& section_name,
                               const std::vector<CVar>& desired);
// Edit matching entries without creating a section or adding missing keys.
std::string UpdateExistingKeys(const std::string& original,
                               const std::string& section_name,
                               const std::vector<CVar>& desired);
}
