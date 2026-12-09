#pragma once
#include "engine/EngineDetectionRules.h"
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <string>
#include <vector>

namespace ueopt {
struct Scores {
  int ue3=0,ue4=0,ue5=0,modern=0;
  bool packaged_content=false;
  std::vector<std::string> evidence;
  void Add(int& score,int points,const std::string& why) {
    if(std::find(evidence.begin(),evidence.end(),why)!=evidence.end()) return;
    score=std::min(100,score+points);
    evidence.push_back(why);
  }
};
inline std::string Lower(std::string text) {
  std::transform(text.begin(),text.end(),text.begin(),
    [](unsigned char c){return char(std::tolower(c));});
  return text;
}
void InspectExe(const std::filesystem::path& path,Scores& scores,
                EngineDetection& result,const EngineDetectionRules& rules);
void InspectInstall(const std::filesystem::path& executable,Scores& scores,
                    const EngineDetectionRules& rules);
}
