#include "UE3Settings.h"
#include "UE3SettingsTransform.h"
#include "UE3IniDocument.h"
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iterator>
#include <map>
#include <string>
#include <vector>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif
namespace ueopt {
namespace fs=std::filesystem;
namespace ue3_settings {
bool Fail(std::string* error,const std::string& s){if(error)*error=s;return false;}
void Ok(std::string* error){if(error)error->clear();}
}
namespace {
using ue3_settings::Fail;
using ue3_settings::Ok;
using ue3_settings::Transform;
using ue3_settings::OriginalTextureLimits;
using ue3_ini::Lower;
using ue3_ini::Trim;
using ue3_ini::Line;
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
bool IniPath(const fs::path& file,std::string* error) {
  const auto filename=Lower(file.filename().string());
  if(filename.size()<=18 || filename.substr(filename.size()-18)!="systemsettings.ini")
    return Fail(error,"UE3 requiere un archivo *SystemSettings.ini reconocido.");
  if(Lower(file.parent_path().filename().string())!="config")
    return Fail(error,"UE3 requiere una carpeta Config.");
  std::error_code ec;
  const auto status=fs::symlink_status(file,ec);
  if(ec || !fs::is_regular_file(status) || fs::is_symlink(status))
    return Fail(error,"El INI UE3 no es un archivo regular accesible.");
  return true;
}
bool Read(const fs::path& file,std::string& bytes,std::string* error) {
  if(!IniPath(file,error))return false;
  std::error_code ec;
  if(fs::file_size(file,ec)>8*1024*1024 || ec)
    return Fail(error,"INI UE3 demasiado grande o inaccesible.");
  std::ifstream stream(file,std::ios::binary);
  if(!stream)return Fail(error,"No se pudo leer el INI UE3.");
  bytes.assign(std::istreambuf_iterator<char>(stream),std::istreambuf_iterator<char>());
  if(stream.bad() || bytes.find('\0')!=std::string::npos ||
     (bytes.size()>=2 && ((static_cast<unsigned char>(bytes[0])==255 && static_cast<unsigned char>(bytes[1])==254) ||
                          (static_cast<unsigned char>(bytes[0])==254 && static_cast<unsigned char>(bytes[1])==255))))
    return Fail(error,"Codificacion UE3 incompatible (UTF-16 o bytes nulos).");
  return true;
}
bool AtomicWrite(const fs::path& file,const std::string& content,std::string* error) {
  fs::path temp=file;
  temp+=".ueopt-tmp-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
#ifdef _WIN32
  HANDLE h=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
  if(h==INVALID_HANDLE_VALUE)return Fail(error,"No se pudo crear temporal UE3.");
  bool success=true;size_t at=0;
  while(success && at<content.size()){
    DWORD done=0;const DWORD count=DWORD(std::min<size_t>(content.size()-at,1<<20));
    success=WriteFile(h,content.data()+at,count,&done,nullptr)!=FALSE && done==count;
    at+=done;
  }
  if(success)success=FlushFileBuffers(h)!=FALSE;
  if(!CloseHandle(h))success=false;
  if(success)success=MoveFileExW(temp.c_str(),file.c_str(),
                                 MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=FALSE;
#else
  std::ofstream stream(temp,std::ios::binary);
  bool success=bool(stream);
  if(success){stream.write(content.data(),content.size());stream.close();success=bool(stream);}
  if(success){std::error_code ec;fs::rename(temp,file,ec);success=!ec;}
#endif
  if(!success){std::error_code ec;fs::remove(temp,ec);return Fail(error,"No se pudo guardar UE3 de forma atomica.");}
  return true;
}
}
fs::path UE3BackupPath(const fs::path& ini){auto backup=ini;backup+=".ueoptimizer.ue3.bak";return backup;}
bool LoadUE3Settings(const fs::path& ini,UE3Values& values,
                     std::string* error,UE3Presence* present) {
  std::string bytes;
  if(!Read(ini,bytes,error))return false;
  UE3Values parsed;
  parsed.fill(-1);
  UE3Presence found{};
  bool inside=false;
  for(const auto& line:Split(bytes)) {
    int i=-1;std::string s;
    if(Extract(line,inside,i,s)) {
      parsed[size_t(i)]=Number(i,s);
      found[size_t(i)]=parsed[size_t(i)]>=0;
    }
  }
  values=parsed;
  if(present)*present=found;
  Ok(error);return true;
}
bool LoadUE3Fullscreen(const fs::path& ini,int& value,
                       bool& available,std::string* error) {
  std::string bytes;
  if(!Read(ini,bytes,error))return false;
  value=-1;
  available=false;
  bool inside=false;
  for(const auto& line:Split(bytes)) {
    int index=-1;std::string ignored;
    if(Extract(line,inside,index,ignored) || !inside)continue;
    const auto text=Trim(line.body);
    if(text.empty() || text[0]==';'||text[0]=='#')continue;
    const auto eq=text.find('=');
    if(eq==std::string::npos || Lower(Trim(text.substr(0,eq)))!="fullscreen")continue;
    std::string raw=Trim(text.substr(eq+1));
    const auto comment=raw.find_first_of(";#");
    if(comment!=std::string::npos)raw=Trim(raw.substr(0,comment));
    value=Number(0,raw);
    available=value==0 || value==1;
  }
  Ok(error);
  return true;
}
bool LoadUE3TextureMaxLOD(const fs::path& ini,int& value,
                          std::string* error,bool* available,UE3TextureLODInfo* info) {
  if(available)*available=false;
  if(info)*info={};
  std::string bytes;
  if(!Read(ini,bytes,error))return false;
  int detected=-1;
  bool any_group=false,valid_groups=true,have_first=false;
  UE3TextureLODInfo summary;
  const auto originals=OriginalTextureLimits(ini);
  std::map<std::string,int> occurrences;
  std::string section;
  for(const auto& line:Split(bytes)) {
    const auto trimmed=Trim(line.body);
    if(trimmed.size()>2 && trimmed[0]=='[') {
      const auto end=trimmed.find(']');
      if(end!=std::string::npos)section=Trim(trimmed.substr(1,end-1));
    }
    if(!TextureKey(line.body))continue;
    any_group=true;
    size_t min_begin=0,min_end=0,max_begin=0,max_end=0;
    int minimum=-1,current=-1;
    if(!TextureBounds(line.body,minimum,current,min_begin,min_end,max_begin,max_end)) {
      valid_groups=false;
      continue;
    }
    ++summary.groups;
    if(summary.lowest<0 || current<summary.lowest)summary.lowest=current;
    if(current>summary.highest)summary.highest=current;
    const auto saved=originals.find(TextureId(section,line.body,occurrences));
    const int source_max=saved!=originals.end()?std::max(current,saved->second.second):current;
    if(source_max>summary.original_highest)summary.original_highest=source_max;
    if(source_max>current)summary.reduced_from_backup=true;
    if(!have_first) {detected=current;have_first=true;}
    else if(detected!=current)detected=-2;
  }
  value=detected;
  if(available)*available=any_group && valid_groups && summary.groups>0;
  if(info)*info=summary;
  Ok(error);
  return true;
}
bool PreviewUE3Settings(const fs::path& ini,const UE3Options& options,
                        std::string& preview,std::string* error) {
  std::string bytes,edited,changes;
  if(!Read(ini,bytes,error) || !Transform(ini,bytes,options,edited,changes,error))return false;
  preview=changes;return true;
}
bool ApplyUE3Settings(const fs::path& ini,const UE3Options& options,std::string* error) {
  std::string original,edited,changes;
  if(!Read(ini,original,error) || !Transform(ini,original,options,edited,changes,error))return false;
  if(edited==original){Ok(error);return true;}
  const auto backup=UE3BackupPath(ini);
  std::error_code ec;
  if(fs::exists(backup,ec) && !fs::is_regular_file(fs::symlink_status(backup,ec)))
    return Fail(error,"Backup UE3 existente no es archivo regular.");
  if(ec)return Fail(error,"No se pudo inspeccionar el backup UE3.");
#ifdef _WIN32
  const DWORD attrs=GetFileAttributesW(ini.c_str());
  if(attrs==INVALID_FILE_ATTRIBUTES || (attrs&FILE_ATTRIBUTE_READONLY))
    return Fail(error,"INI UE3 de solo lectura. No se modifico.");
#endif
  if(!fs::exists(backup,ec) && !AtomicWrite(backup,original,error))return false;
  return AtomicWrite(ini,edited,error);
}
bool RestoreUE3Settings(const fs::path& ini,std::string* error) {
  if(!IniPath(ini,error))return false;
  const auto backup=UE3BackupPath(ini);
  std::error_code ec;
  if(!fs::is_regular_file(fs::symlink_status(backup,ec)) || ec)
    return Fail(error,"No existe un respaldo UE3 valido.");
  std::string original;
  if(fs::file_size(backup,ec)>8*1024*1024 || ec)
    return Fail(error,"Respaldo UE3 demasiado grande o ilegible.");
  std::ifstream input(backup,std::ios::binary);
  if(!input)return Fail(error,"No se pudo abrir respaldo UE3.");
  original.assign(std::istreambuf_iterator<char>(input),std::istreambuf_iterator<char>());
  if(input.bad())return Fail(error,"No se pudo leer respaldo UE3.");
  input.close(); // Windows cannot remove the backup while it is open.
#ifdef _WIN32
  const DWORD attrs=GetFileAttributesW(ini.c_str());
  if(attrs==INVALID_FILE_ATTRIBUTES || (attrs&FILE_ATTRIBUTE_READONLY))
    return Fail(error,"INI UE3 de solo lectura. No se modifico.");
#endif
  if(!AtomicWrite(ini,original,error))return false;
  fs::remove(backup,ec);
  if(ec)return Fail(error,"Restaurado, pero no se pudo eliminar el backup UE3.");
  Ok(error);return true;
}
}
