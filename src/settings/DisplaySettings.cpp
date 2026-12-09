#include "DisplaySettings.h"
#include "DisplayIniDocument.h"
#include "DisplayIniStorage.h"
#include "game/modern/ModernConfigPaths.h"
#include <algorithm>
#include <array>
#include <map>
#include <system_error>

namespace ueopt {
namespace fs = std::filesystem;
namespace {
using display_ini::Lower;
using display_ini::Split;
using display_ini::Section;
using display_ini::Key;
using display_ini::Value;
using display_ini::ReadBool;
using display_ini::ReadInt;
using display_ini::ReadFPS;
using display_ini::IsSettingsSection;
using display_ini::Update;
using display_ini::UpdateScalability;
using display_storage::Fail;
using display_storage::Clear;
using display_storage::ReadBytes;
using display_storage::ValidDestination;
using display_storage::SaveEditedIni;
}
fs::path FindGameUserSettingsIni(const ScanResult& scan) {
  const auto folder=modern_config::SelectFolder(scan);
  return folder.empty()?fs::path{}:folder/"GameUserSettings.ini";
}
bool ValidateDisplaySettings(const DisplaySettings& s,std::string* error) {
  if(s.width<640||s.width>7680||s.height<480||s.height>4320)
    return Fail(error,"Resolucion fuera de 640x480 a 7680x4320.");
  if(s.fullscreen_mode<0||s.fullscreen_mode>2)
    return Fail(error,"Modo de pantalla invalido.");
  if(s.fps_limit<0||s.fps_limit>500)
    return Fail(error,"Limite FPS fuera de 0 a 500.");
  if(s.resolution_quality!=-1 &&
     (s.resolution_quality<50 || s.resolution_quality>100))
    return Fail(error,"La resolucion interna debe estar entre 50% y 100%.");
  for(int quality:s.quality)
    if(quality < -1 || quality > 4)
      return Fail(error,"Calidad grafica fuera de -1 a 4.");
  Clear(error);return true;
}
bool LoadDisplaySettings(const fs::path& ini,DisplaySettings& data,std::string* error) {
  std::string bytes;
  if(!ReadBytes(ini,bytes,error)) return false;
  DisplaySettings result=data;
  bool inside=false;
  bool in_scalability=false;
  // Multiple game-specific classes may carry conflicting saved values.
  // Prefer the first valid setting of each kind, matching the primary class
  // chosen by Update(), rather than letting the last class override the UI.
  std::array<bool,6> display_seen{};
  const auto lines=Split(bytes);
  for(size_t i=0;i<lines.size();++i) {
    // Iterate the original lines; the first one may include UTF-8 BOM.
    std::string line=lines[i].text;
    if(i==0 && line.size()>=3&&(unsigned char)line[0]==0xef &&
       (unsigned char)line[1]==0xbb&&(unsigned char)line[2]==0xbf) line.erase(0,3);
    const auto section=Section(line);
    if(!section.empty()) {
      inside=IsSettingsSection(section);
      in_scalability=section=="scalabilitygroups";
      continue;
    }
    if(in_scalability) {
      const auto key=Key(line);
      if(key=="sg.resolutionquality") {
        int quality=-1;
        if(ReadFPS(Value(line),quality) && quality>=50 && quality<=100)
          result.resolution_quality=quality;
      }
      for(size_t j=0;j<kScalabilityKeys.size();++j)
        if(key==Lower(kScalabilityKeys[j])) {
          int level=-1;
          if(ReadInt(Value(line),level) && level>=0 && level<=4)
            result.quality[j]=level;
          break;
        }
    }
    if(!inside) continue;
    const auto key=Key(line),value=Value(line);
    size_t index=display_seen.size();
    if(key=="resolutionsizex") index=0;
    else if(key=="resolutionsizey") index=1;
    else if(key=="fullscreenmode") index=2;
    else if(key=="busevsync") index=3;
    else if(key=="busedynamicresolution") index=4;
    else if(key=="frameratelimit") index=5;
    if(index==display_seen.size() || display_seen[index]) continue;
    bool parsed=false;
    if(index==3) parsed=ReadBool(value,result.vsync);
    else if(index==4) parsed=ReadBool(value,result.dynamic_resolution);
    else if(index==5) parsed=ReadFPS(value,result.fps_limit);
    else if(index==0) parsed=ReadInt(value,result.width);
    else if(index==1) parsed=ReadInt(value,result.height);
    else parsed=ReadInt(value,result.fullscreen_mode);
    display_seen[index]=parsed;
  }
  if(!ValidateDisplaySettings(result,error)) return false;
  data=result;return true;
}
bool SaveDisplaySettings(const fs::path& ini,const DisplaySettings& data,std::string* error) {
  if(!ValidateDisplaySettings(data,error)||!ValidDestination(ini,error)) return false;
  std::error_code ec;
  const bool exists=fs::is_regular_file(ini,ec);
  std::string original;
  if(exists && !ReadBytes(ini,original,error)) return false;
  return SaveEditedIni(ini,original,Update(original,data),exists,error);
}
bool SaveAllDisplaySettings(const fs::path& ini,const DisplaySettings& data,std::string* error) {
  if(!ValidateDisplaySettings(data,error)||!ValidDestination(ini,error)) return false;
  std::error_code ec;
  const bool exists=fs::is_regular_file(ini,ec);
  std::string original;
  if(exists && !ReadBytes(ini,original,error)) return false;
  const auto edited=UpdateScalability(Update(original,data),data);
  return SaveEditedIni(ini,original,edited,exists,error);
}
bool PreviewAllDisplaySettings(const fs::path& ini,const DisplaySettings& data,
                               std::string& preview,std::string* error) {
  preview.clear();
  if(!ValidateDisplaySettings(data,error) || !ValidDestination(ini,error)) return false;
  std::error_code ec;
  const bool exists=fs::is_regular_file(ini,ec);
  if(ec) return Fail(error,"No se pudo consultar GameUserSettings.ini.");
  std::string original;
  if(exists && !ReadBytes(ini,original,error)) return false;
  const auto after=UpdateScalability(Update(original,data),data);
  const auto collect=[](const std::string& bytes) {
    std::map<std::string,std::string> items;
    std::string section;
    for(const auto& line:Split(bytes)) {
      std::string content=line.text;
      if(content.size()>=3 &&
         (unsigned char)content[0]==0xef && (unsigned char)content[1]==0xbb &&
         (unsigned char)content[2]==0xbf) content.erase(0,3);
      const auto name=Section(content);
      if(!name.empty()){section=name;continue;}
      const auto key=Key(content);
      if(!key.empty()) items["["+section+"] "+key]=Value(content);
    }
    return items;
  };
  const auto previous=collect(original),updated=collect(after);
  for(const auto& item:updated) {
    const auto found=previous.find(item.first);
    if(found!=previous.end() && found->second==item.second) continue;
    if(preview.size()>10000){preview+="... (vista previa limitada)\n";break;}
    preview+=item.first+" : "+(found==previous.end()?"(nueva)":found->second)+
      " -> "+item.second+"\n";
  }
  if(preview.empty()) preview="GameUserSettings.ini: los valores ya coinciden con el archivo.";
  Clear(error);
  return true;
}
bool SaveScalabilitySettings(const fs::path& ini,const DisplaySettings& data,std::string* error) {
  if(!ValidateDisplaySettings(data,error)||!ValidDestination(ini,error)) return false;
  std::error_code ec;
  const bool exists=fs::is_regular_file(ini,ec);
  std::string original;
  if(exists && !ReadBytes(ini,original,error)) return false;
  return SaveEditedIni(ini,original,UpdateScalability(original,data),exists,error);
}
}
