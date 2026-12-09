#pragma once
#include "UE3Settings.h"
#include <cstddef>
#include <map>
#include <string>
#include <vector>

namespace ueopt::ue3_ini {
struct Line { std::string body,eol; };
std::string Lower(std::string s);
std::string Trim(const std::string& s);
std::vector<Line> Split(const std::string& text);
std::string Join(const std::vector<Line>& lines);
bool BoolIndex(int i);
bool TextureKey(const std::string& text);
bool TextureBounds(const std::string& line,int& minimum,int& maximum,
                   size_t& min_begin,size_t& min_end,size_t& max_begin,size_t& max_end);
std::string TextureId(const std::string& section,const std::string& line,
                      std::map<std::string,int>& occurrences);
bool Extract(const Line& line,bool& in_section,int& index,std::string& val);
int Number(int i,const std::string& value);
std::string ValueFor(int i,int v);
std::string ReplaceValue(const std::string& old,const std::string& after);
}
