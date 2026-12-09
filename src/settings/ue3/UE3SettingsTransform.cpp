#include "UE3SettingsTransform.h"
#include "UE3IniDocument.h"
#include <algorithm>
#include <fstream>
#include <iterator>
#include <map>
#include <string>

namespace ueopt::ue3_settings {
namespace fs=std::filesystem;
using ue3_ini::Lower;
using ue3_ini::Trim;
using ue3_ini::Split;
using ue3_ini::Join;
using ue3_ini::BoolIndex;
using ue3_ini::TextureKey;
using ue3_ini::TextureBounds;
using ue3_ini::TextureId;
using ue3_ini::Extract;
using ue3_ini::Number;
using ue3_ini::ValueFor;
using ue3_ini::ReplaceValue;

TextureLimits OriginalTextureLimits(const fs::path& ini) {
  const auto backup=UE3BackupPath(ini);
  std::error_code ec;
  const auto status=fs::symlink_status(backup,ec);
  if(ec || !fs::is_regular_file(status) || fs::is_symlink(status))return {};
  const auto size=fs::file_size(backup,ec);
  if(ec || size>8*1024*1024)return {};
  std::ifstream file(backup,std::ios::binary);
  if(!file)return {};
  const std::string bytes{std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};
  if(file.bad() || bytes.find('\0')!=std::string::npos)return {};
  TextureLimits limits;
  std::map<std::string,int> occurrences;
  std::string section;
  for(const auto& line:Split(bytes)) {
    const auto trimmed=Trim(line.body);
    if(trimmed.size()>2 && trimmed[0]=='[') {
      const auto end=trimmed.find(']');
      if(end!=std::string::npos)section=Trim(trimmed.substr(1,end-1));
    }
    if(!TextureKey(line.body))continue;
    size_t min_begin=0,min_end=0,max_begin=0,max_end=0;
    int minimum=-1,maximum=-1;
    if(!TextureBounds(line.body,minimum,maximum,min_begin,min_end,max_begin,max_end))return {};
    limits.emplace(TextureId(section,line.body,occurrences),
                   std::make_pair(minimum,maximum));
  }
  return limits;
}
static bool Valid(const UE3Options& options,std::string* error) {
  for(size_t i=0;i<options.chosen.size();++i) {
    const int v=options.chosen[i];
    if(v==-1 || (BoolIndex(int(i)) && (v==0||v==1)) ||
       (i==6 && v>=50 && v<=100) ||
       (i==7 && (v==1||v==2||v==4||v==8||v==16)) ||
       (i==10 && v>=320 && v<=7680) || (i==11 && v>=240 && v<=4320) ||
       (i==14 && v>=0 && v<=3) || (i==21 && v>=0 && v<=2) ||
       (i==22 && v>=750 && v<=2000) ||
       ((i==23 || i==24) && v>=32 && v<=4096))continue;
    return Fail(error,"Valor UE3 fuera de las opciones permitidas.");
  }
  if((options.chosen[10]<0)!=(options.chosen[11]<0))
    return Fail(error,"ResX y ResY deben ajustarse juntos.");
  if(options.fullscreen!=-1 && options.fullscreen!=0 && options.fullscreen!=1)
    return Fail(error,"Fullscreen UE3 debe ser True, False o Conservar.");
  if(options.texture_max_lod!=-1 &&
     (options.texture_max_lod<64 || options.texture_max_lod>16384))
    return Fail(error,"MaxLODSize debe estar entre 64 y 16384.");
  return true;
}
bool Transform(const fs::path& ini,const std::string& original,const UE3Options& options,
               std::string& edited,std::string& changes,std::string* error) {
  if(!Valid(options,error))return false;
  auto lines=Split(original);
  bool inside=false;
  UE3Presence found{};
  bool fullscreen_found=false;
  size_t texture_groups=0;
  size_t texture_changed=0,min_changed=0;
  size_t modified=0;
  std::string texture_changes;
  std::string section;
  const auto originals=options.texture_max_lod>=0?OriginalTextureLimits(ini):TextureLimits{};
  std::map<std::string,int> occurrences;
  for(auto& line:lines) {
    const auto trimmed=Trim(line.body);
    if(trimmed.size()>2 && trimmed[0]=='[') {
      const auto e=trimmed.find(']');
      if(e!=std::string::npos)section=Trim(trimmed.substr(1,e-1));
    }
    if(options.texture_max_lod>=0 && TextureKey(line.body)) {
      size_t first=0,last=0,min_first=0,min_last=0;
      int minimum=-1,maximum=-1;
      if(!TextureBounds(line.body,minimum,maximum,min_first,min_last,first,last))
        return Fail(error,"Grupo de texturas con MinLODSize/MaxLODSize invalido: "+section);
      ++texture_groups;
      const auto saved=originals.find(TextureId(section,line.body,occurrences));
      const bool restoring=saved!=originals.end() && maximum<saved->second.second;
      const int source_max=restoring?saved->second.second:maximum;
      const int source_min=restoring?saved->second.first:minimum;
      const int cap=std::min(source_max,options.texture_max_lod);
      const int adjusted_min=std::min(source_min,cap);
      if(maximum!=cap || minimum!=adjusted_min) {
        const auto eq=line.body.find('=');
        const auto group=Trim(line.body.substr(0,eq));
        if(texture_changed<60) {
          texture_changes+="["+section+"] "+group+" MaxLODSize: "+
            std::to_string(maximum)+" -> "+std::to_string(cap);
          if(minimum!=adjusted_min)texture_changes+="; MinLODSize: "+
            std::to_string(minimum)+" -> "+std::to_string(adjusted_min);
          texture_changes+="\n";
        }
        // Replace the later offset first, preserving all other tuple fields.
        if(minimum!=adjusted_min) {
          if(min_first>first) {
            line.body.replace(min_first,min_last-min_first,std::to_string(adjusted_min));
            line.body.replace(first,last-first,std::to_string(cap));
          } else {
            line.body.replace(first,last-first,std::to_string(cap));
            line.body.replace(min_first,min_last-min_first,std::to_string(adjusted_min));
          }
          ++min_changed;
        } else line.body.replace(first,last-first,std::to_string(cap));
        ++texture_changed;
        ++modified;
      }
    }
    int i=-1;std::string before;
    const bool recognized=Extract(line,inside,i,before);
    if(inside && !recognized) {
      const auto trimmed=Trim(line.body);
      if(!trimmed.empty() && trimmed[0]!=';' && trimmed[0]!='#') {
        const auto eq=trimmed.find('=');
        if(eq!=std::string::npos && Lower(Trim(trimmed.substr(0,eq)))=="fullscreen") {
          fullscreen_found=true;
          auto old=Trim(trimmed.substr(eq+1));
          const auto comment=old.find_first_of(";#");
          if(comment!=std::string::npos)old=Trim(old.substr(0,comment));
          const int detected_fullscreen=Number(0,old);
          if(options.fullscreen>=0 && detected_fullscreen<0)
            return Fail(error,"Fullscreen UE3 no tiene un booleano valido; se conserva el valor del juego.");
          if(options.fullscreen>=0 && detected_fullscreen!=options.fullscreen) {
            const std::string after=options.fullscreen==1?"True":"False";
            line.body=ReplaceValue(line.body,after);
            changes+="Fullscreen: "+old+" -> "+after+"\n";
            ++modified;
          }
        }
      }
    }
    if(!recognized)continue;
    found[size_t(i)]=true;
    const int choice=options.chosen[size_t(i)];
    if(choice<0)continue;
    if(Number(i,before)<0)
      return Fail(error,std::string("Valor UE3 invalido en [SystemSettings] ")+kUE3Keys[size_t(i)]+
                  "; se conserva el dato original.");
    const std::string after=ValueFor(i,choice);
    if(Number(i,before)==choice)continue;
    line.body=ReplaceValue(line.body,after);
    changes+=std::string(kUE3Keys[size_t(i)])+": "+before+" -> "+after+"\n";
    ++modified;
  }
  for(size_t i=0;i<found.size();++i)
    if(options.chosen[i]>=0 && !found[i])
      return Fail(error,std::string("No se encontro [SystemSettings] ")+kUE3Keys[i]+
                  "; no se agregan opciones desconocidas a este juego.");
  if(options.fullscreen>=0 && !fullscreen_found)
    return Fail(error,"No se encontro Fullscreen en [SystemSettings]; no se agrega a juegos que no lo usan.");
  if(options.texture_max_lod>=0 && !texture_groups)
    return Fail(error,"No se encontraron grupos TEXTUREGROUP_ con MaxLODSize.");
  if(options.texture_max_lod>=0) {
    const std::string summary="Limite global MaxLODSize: "+std::to_string(options.texture_max_lod)+
      " px | "+std::to_string(texture_groups)+" grupos revisados | "+
      std::to_string(texture_changed)+" ajustados | "+
      std::to_string(min_changed)+" MinLODSize ajustados\n";
    changes=summary+texture_changes+
      (texture_changed>60?"... y "+std::to_string(texture_changed-60)+
       " grupos adicionales (todos incluidos al aplicar).\n":"")+changes;
  }
  edited=Join(lines);
  if(!modified)changes="No hay modificaciones pendientes.";
  Ok(error);
  return true;
}
} // namespace ueopt::ue3_settings
