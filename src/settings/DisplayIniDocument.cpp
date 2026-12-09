#include "DisplayIniDocument.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <cctype>

namespace ueopt::display_ini {
std::string Trim(const std::string& input) {
  auto begin=input.find_first_not_of(" \t\r\n");
  if(begin==std::string::npos) return {};
  return input.substr(begin,input.find_last_not_of(" \t\r\n")-begin+1);
}
std::string Lower(std::string value) {
  std::transform(value.begin(),value.end(),value.begin(),
                 [](unsigned char ch){return char(std::tolower(ch));});
  return value;
}
bool ReadBool(std::string value,bool& output) {
  value=Lower(Trim(value));
  if(value=="true"||value=="1") {output=true;return true;}
  if(value=="false"||value=="0") {output=false;return true;}
  return false;
}
bool ReadInt(std::string value,int& output) {
  value=Trim(value);
  if(value.empty()) return false;
  auto result=std::from_chars(value.data(),value.data()+value.size(),output);
  return result.ec==std::errc() && result.ptr==value.data()+value.size();
}
bool ReadFPS(std::string value,int& output) {
  value=Trim(value);
  const auto end=value.find('.');
  if(end!=std::string::npos) {
    if(value.find_first_not_of('0',end+1)!=std::string::npos) return false;
    value.resize(end);
  }
  return ReadInt(value,output);
}
std::string Section(const std::string& line) {
  auto value=Lower(Trim(line));
  if(value.size()<3||value.front()!='['||value.back()!=']') return {};
  return value.substr(1,value.size()-2);
}
bool IsSettingsSection(const std::string& name) {
  // Includes UGameUserSettings subclasses such as
  // /Script/Helios.HeliosGameUserSettings and
  // /Script/TarsierUtilities.TarGameUserSettings. Match the actual class
  // suffix, not only the literal ".GameUserSettings" class name.
  if(name.rfind("/script/",0)!=0) return false;
  const auto dot=name.rfind('.');
  constexpr size_t suffix_size=sizeof("gameusersettings")-1;
  return dot!=std::string::npos && dot>sizeof("/script/")-1 &&
         name.size()>=dot+1+suffix_size &&
         name.compare(name.size()-suffix_size,suffix_size,"gameusersettings")==0;
}
std::vector<Line> Split(const std::string& bytes) {
  std::vector<Line> result;
  size_t pos=0;
  while(pos<bytes.size()) {
    const auto next=bytes.find('\n',pos);
    if(next==std::string::npos) {
      result.push_back({bytes.substr(pos),{}});
      break;
    }
    const bool cr=next>pos && bytes[next-1]=='\r';
    result.push_back({bytes.substr(pos,next-pos-(cr?1:0)),cr?"\r\n":"\n"});
    pos=next+1;
  }
  return result;
}
std::string Join(const std::vector<Line>& lines) {
  std::string output;
  for(const auto& line:lines) output+=line.text+line.ending;
  return output;
}
std::string Key(const std::string& line) {
  const auto trimmed=Trim(line);
  if(trimmed.empty()||trimmed[0]==';'||trimmed[0]=='#') return {};
  auto pos=trimmed.find('=');
  if(pos==std::string::npos) return {};
  return Lower(Trim(trimmed.substr(0,pos)));
}
std::string Value(const std::string& line) {
  auto pos=line.find('=');
  if(pos==std::string::npos) return {};
  std::string value=line.substr(pos+1);
  auto comment=value.find(';');
  if(comment!=std::string::npos) value.resize(comment);
  return Trim(value);
}
std::string WriteKey(const std::string& old,const std::string& name,const std::string& value) {
  const auto equal=old.find('=');
  if(equal==std::string::npos) return name+"="+value;
  // Keep the game's key spelling, indentation, spaces around '=', trailing
  // whitespace and inline comments. Only replace the value's bytes.
  const size_t after_equal=equal+1;
  const auto first=old.find_first_not_of(" \t",after_equal);
  const size_t begin=first==std::string::npos?old.size():first;
  const auto comment=old.find(';',begin);
  size_t end=comment==std::string::npos?old.size():comment;
  while(end>begin && (old[end-1]==' ' || old[end-1]=='\t')) --end;
  return old.substr(0,begin)+value+old.substr(end);
}
std::string Update(const std::string& bytes,const DisplaySettings& data) {
  std::vector<Line> lines=Split(bytes);
  const std::string ending=bytes.find("\r\n")!=std::string::npos?"\r\n":"\n";
  // Primary section receives all display settings. Every additional
  // UGameUserSettings subclass receives the same resolution values, including
  // existing confirmed and desired sizes. This avoids stale settings in
  // games that store multiple UGameUserSettings classes in the same file.
  // Do not alter benchmark recommendations (LastRecommendedScreenWidth/Height),
  // which can legitimately contain -1 to indicate no recommendation.
  constexpr size_t kRequired=6;
  const std::array<std::pair<std::string,std::string>,13> keys={{
    {"ResolutionSizeX",std::to_string(data.width)},
    {"ResolutionSizeY",std::to_string(data.height)},
    {"FullscreenMode",std::to_string(data.fullscreen_mode)},
    {"bUseVSync",data.vsync?"True":"False"},
    {"FrameRateLimit",std::to_string(data.fps_limit)+".000000"},
    {"bUseDynamicResolution",data.dynamic_resolution?"True":"False"},
    {"LastUserConfirmedResolutionSizeX",std::to_string(data.width)},
    {"LastUserConfirmedResolutionSizeY",std::to_string(data.height)},
    {"DesiredScreenWidth",std::to_string(data.width)},
    {"DesiredScreenHeight",std::to_string(data.height)},
    {"LastUserConfirmedDesiredScreenWidth",std::to_string(data.width)},
    {"LastUserConfirmedDesiredScreenHeight",std::to_string(data.height)},
    {"LastConfirmedFullscreenMode",std::to_string(data.fullscreen_mode)}
  }};
  struct Range {size_t begin,end;};
  std::vector<Range> sections;
  for(size_t i=0;i<lines.size();++i) {
    std::string section=Section(lines[i].text);
    if(i==0 && lines[i].text.size()>=3 &&
       (unsigned char)lines[i].text[0]==0xef &&
       (unsigned char)lines[i].text[1]==0xbb &&
       (unsigned char)lines[i].text[2]==0xbf)
      section=Section(lines[i].text.substr(3));
    if(section.empty()) continue;
    if(!sections.empty() && sections.back().end==lines.size())
      sections.back().end=i;
    if(IsSettingsSection(section)) sections.push_back({i+1,lines.size()});
  }
  if(sections.empty()) {
    if(!lines.empty()&&lines.back().ending.empty()) lines.back().ending=ending;
    lines.push_back({"[/Script/Engine.GameUserSettings]",ending});
    sections.push_back({lines.size(),lines.size()});
  }
  // Apply from the last section backwards so insertion does not invalidate
  // the positions of any earlier section.
  for(size_t s=sections.size();s>0;--s) {
    const bool primary=s==1;
    const auto range=sections[s-1];
    std::array<bool,13> seen{};
    for(size_t i=range.begin;i<range.end;++i) {
      const auto key=Key(lines[i].text);
      for(size_t j=0;j<keys.size();++j) {
        // Secondary sections only change resolution fields. Other options
        // are game-specific and must not be overwritten by accident.
        const bool resolution=j==0 || j==1 || (j>=6 && j<=11);
        if(!primary && !resolution) continue;
        if(key!=Lower(keys[j].first)) continue;
        if(Value(lines[i].text)!=keys[j].second)
          lines[i].text=WriteKey(lines[i].text,keys[j].first,keys[j].second);
        seen[j]=true;
        break;
      }
    }
    std::vector<Line> additions;
    for(size_t j=0;j<(primary?kRequired:2);++j)
      if(!seen[j]) additions.push_back({keys[j].first+"="+keys[j].second,ending});
    if(additions.empty()) continue;
    if(range.end==lines.size() && range.end>0 && lines.back().ending.empty())
      lines.back().ending=ending;
    lines.insert(lines.begin()+static_cast<std::ptrdiff_t>(range.end),
                 additions.begin(),additions.end());
  }
  return Join(lines);
}
std::string UpdateScalability(const std::string& bytes,const DisplaySettings& data) {
  bool any=data.resolution_quality>=0;
  for(int level:data.quality) if(level>=0) any=true;
  if(!any) return bytes;
  auto lines=Split(bytes);
  const std::string ending=bytes.find("\r\n")!=std::string::npos?"\r\n":"\n";
  std::array<bool,kScalabilityKeys.size()> seen{};
  bool resolution_seen=false;
  size_t insertion=lines.size();
  bool inside=false,found=false;
  for(size_t i=0;i<lines.size();++i) {
    std::string section_line=lines[i].text;
    if(i==0 && section_line.size()>=3 &&
       (unsigned char)section_line[0]==0xef &&
       (unsigned char)section_line[1]==0xbb &&
       (unsigned char)section_line[2]==0xbf)
      section_line.erase(0,3);
    const auto section=Section(section_line);
    if(!section.empty()) {
      if(inside) {insertion=i;inside=false;}
      if(section=="scalabilitygroups" && !found) {
        inside=true;found=true;insertion=i+1;
      }
      continue;
    }
    if(!inside) continue;
    insertion=i+1;
    const auto key=Key(lines[i].text);
    if(data.resolution_quality>=0 && key=="sg.resolutionquality") {
      const auto value=std::to_string(data.resolution_quality);
      int existing=-1;
      if((!ReadFPS(Value(lines[i].text),existing) ||
          existing!=data.resolution_quality) && Value(lines[i].text)!=value)
        lines[i].text=WriteKey(lines[i].text,"sg.ResolutionQuality",value);
      resolution_seen=true;
      continue;
    }
    for(size_t j=0;j<kScalabilityKeys.size();++j) {
      if(data.quality[j]<0 || key!=Lower(kScalabilityKeys[j])) continue;
      const auto value=std::to_string(data.quality[j]);
      if(Value(lines[i].text)!=value)
        lines[i].text=WriteKey(lines[i].text,kScalabilityKeys[j],value);
      seen[j]=true;
      break;
    }
  }
  if(!found) {
    if(!lines.empty() && lines.back().ending.empty()) lines.back().ending=ending;
    lines.push_back({"[ScalabilityGroups]",ending});
    insertion=lines.size();
  } else if(insertion==lines.size() && !lines.empty() && lines.back().ending.empty()) {
    // New keys need a line break after the old final line.
    bool missing=data.resolution_quality>=0 && !resolution_seen;
    for(size_t j=0;j<kScalabilityKeys.size();++j)
      if(data.quality[j]>=0 && !seen[j]) missing=true;
    if(missing) lines.back().ending=ending;
  }
  std::vector<Line> additions;
  if(data.resolution_quality>=0 && !resolution_seen)
    additions.push_back({"sg.ResolutionQuality="+
                         std::to_string(data.resolution_quality),ending});
  for(size_t j=0;j<kScalabilityKeys.size();++j)
    if(data.quality[j]>=0 && !seen[j])
      additions.push_back({std::string(kScalabilityKeys[j])+"="+
                           std::to_string(data.quality[j]),ending});
  lines.insert(lines.begin()+static_cast<std::ptrdiff_t>(insertion),
               additions.begin(),additions.end());
  return Join(lines);
}
}
