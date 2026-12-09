#pragma once
#include "DisplaySettings.h"
#include <string>
#include <vector>

namespace ueopt::display_ini {
struct Line { std::string text, ending; };
std::string Trim(const std::string& input);
std::string Lower(std::string value);
bool ReadBool(std::string value,bool& output);
bool ReadInt(std::string value,int& output);
bool ReadFPS(std::string value,int& output);
std::string Section(const std::string& line);
bool IsSettingsSection(const std::string& name);
std::vector<Line> Split(const std::string& bytes);
std::string Key(const std::string& line);
std::string Value(const std::string& line);
std::string Update(const std::string& bytes,const DisplaySettings& data);
std::string UpdateScalability(const std::string& bytes,const DisplaySettings& data);
}
