#include "GameScanner.h"
#include "GameConfigDiscoveryInternal.h"
#include <algorithm>
#include <cstdlib>
#include <set>
#ifdef _WIN32
#include <windows.h>
#endif
namespace ueopt {
namespace fs = std::filesystem;
namespace {
using game_scan::Lower;
using game_scan::IsFile;
using game_scan::IsDir;
using game_scan::CheckConfig;
using game_scan::CheckUE3Folder;
using game_scan::DiscoverInstalledConfigs;
using game_scan::DiscoverUE3Documents;
using game_scan::DiscoverLocalConfigs;
using game_scan::InspectManualFolder;
using game_scan::CandidateScore;
void AddName(std::vector<std::string>& names,const std::string& value) {
  const auto key=Lower(value);
  static const std::set<std::string> ignored={"","binaries","win64","win32","windows","engine",
     "content","saved","config","steamapps","common","game","games","juegos",
     "unrealengine","program files","program files (x86)"};
  if(ignored.count(key)||key.size()>90) return;
  for(const auto& current:names) if(Lower(current)==key) return;
  names.push_back(value);
}
std::string StripExeName(const std::string& value) {
  const auto low=Lower(value);
  for(const char* suffix:{"-win64-shipping","-win32-shipping","-wingdk-shipping",
                           "-windows-shipping","-shipping","-win64","-win32"}) {
    auto n=std::string(suffix);
    if(low.size()>n.size()&&low.compare(low.size()-n.size(),n.size(),n)==0)
      return value.substr(0,value.size()-n.size());
  }
  return value;
}
bool HasPaks(const fs::path& root) {
  std::error_code ec; const auto path=root/"Content"/"Paks";
  if(!IsDir(path)) return false;
  int count=0;
  for(fs::directory_iterator it(path,fs::directory_options::skip_permission_denied,ec),end;
      !ec&&it!=end&&count++<150;it.increment(ec)) {
    if(it->is_regular_file(ec)) {
      auto ext=Lower(Utf8(it->path().extension()));
      if(ext==".pak"||ext==".utoc"||ext==".ucas") return true;
    }
  }
  return false;
}
void FindUprojects(const fs::path& root,std::vector<std::string>& names) {
  if(!IsDir(root)) return;
  std::error_code ec;int count=0;
  for(fs::directory_iterator it(root,fs::directory_options::skip_permission_denied,ec),end;
      !ec&&it!=end&&count++<150;it.increment(ec))
    if(it->is_regular_file(ec)&&Lower(Utf8(it->path().extension()))==".uproject")
      AddName(names,Utf8(it->path().stem()));
}

// A UE3 installation often contains both Engine/Config/BaseSystemSettings.ini
// and <Project>/Config/<Project>SystemSettings.ini. Sort just the system
// settings candidates: the UI edits the first one and must not default to an
// engine template because directory_iterator enumerated Engine first.
void PrioritizeUE3Configs(std::vector<Config>& configs,
                          const std::vector<std::string>& names) {
  std::vector<Config> settings;
  for(const auto& config:configs)
    if(config.category=="UE3 SystemSettings")settings.push_back(config);
  const auto priority=[&](const Config& config) {
    const auto file=Lower(Utf8(config.path.filename()));
    const bool generic=file.compare(0,7,"default")==0 ||
                       file.compare(0,4,"base")==0;
    return (config.source=="Seleccion manual"?1000:0) +
           (!generic?500:0) +
           CandidateScore(Utf8(config.path.parent_path().parent_path().filename()),names);
  };
  std::stable_sort(settings.begin(),settings.end(),
    [&](const Config& a,const Config& b){return priority(a)>priority(b);});
  size_t next=0;
  for(auto& config:configs)
    if(config.category=="UE3 SystemSettings")config=std::move(settings[next++]);
}

}
std::string Utf8(const fs::path& path) {
#ifdef _WIN32
  auto wide=path.wstring();
  if(wide.empty()) return {};
  int count=WideCharToMultiByte(CP_UTF8,0,wide.data(),int(wide.size()),nullptr,0,nullptr,nullptr);
  if(count<=0) return {};
  std::string result(size_t(count),'\0');
  WideCharToMultiByte(CP_UTF8,0,wide.data(),int(wide.size()),&result[0],count,nullptr,nullptr);
  return result;
#else
  return path.u8string();
#endif
}
ScanResult Scan(const fs::path& executable,const fs::path& manual_config_folder) {
  return Scan(executable,manual_config_folder,{});
}
ScanResult Scan(const fs::path& executable,const fs::path& manual_config_folder,
                const fs::path& documents_override) {
  ScanResult result;std::error_code ec;
  result.executable=fs::absolute(executable,ec).lexically_normal();
  if(ec||Lower(Utf8(result.executable.extension()))!=".exe"||!IsFile(result.executable)) {
    result.evidence.push_back("Ejecutable .exe inexistente");
    return result;
  }
  result.engine=DetectUnrealEngine(result.executable);
  const auto stem=Utf8(result.executable.stem());
  const bool shipping=Lower(stem).find("-shipping")!=std::string::npos;
  AddName(result.names,StripExeName(stem));
  std::vector<fs::path> roots;
  auto parent=result.executable.parent_path();
  for(int i=0;i<5&&!parent.empty();++i) {
    if(std::find(roots.begin(),roots.end(),parent)==roots.end()) roots.push_back(parent);
    if(parent==parent.parent_path()) break;
    parent=parent.parent_path();
  }
  for(size_t i=0;i<roots.size();++i) {
    if(i<4) AddName(result.names,Utf8(roots[i].filename()));
    FindUprojects(roots[i],result.names);
  }
  bool packaged=false;std::set<fs::path> seen;
  for(size_t i=0;i<roots.size();++i) {
    const auto& root=roots[i];
    packaged=HasPaks(root)||packaged;
    CheckConfig(root,"Instalacion",seen,result.configs);
    // Stay near the EXE: the fifth ancestor may be the library containing
    // unrelated games. Scan shallow installation descendants only.
    if(i<4)DiscoverInstalledConfigs(root,
      result.engine.generation==UnrealGeneration::UE3 ||
      result.engine.generation==UnrealGeneration::Unknown,
      seen,result.configs);
    for(const auto& name:result.names) {
      const auto dir=root/fs::u8path(name);
      packaged=HasPaks(dir)||packaged;
      CheckConfig(dir,"Instalacion",seen,result.configs);
    }
  }
  if(result.engine.generation==UnrealGeneration::UE3 ||
     result.engine.generation==UnrealGeneration::Unknown) {
    DiscoverUE3Documents(result.names,seen,result.configs,documents_override);
    if(!manual_config_folder.empty())
      CheckUE3Folder(manual_config_folder,"Seleccion manual",seen,result.configs);
    // A matched title-specific UE3 Config directory provides useful
    // evidence when the EXE did not contain a strong generation signature.
    if(result.engine.generation==UnrealGeneration::Unknown &&
       result.engine.valid_pe) {
      for(const auto& config:result.configs)
        if(config.category=="UE3 SystemSettings") {
          result.engine.generation=UnrealGeneration::UE3;
          result.engine.confidence=70;
          result.engine.evidence.push_back("INI UE3 con nombre especifico del juego");
          break;
        }
    }
  }
#ifdef _WIN32
  const wchar_t* local=_wgetenv(L"LOCALAPPDATA");
  if(local&&*local)
    DiscoverLocalConfigs(fs::path(local),result.names,seen,result.configs);
#else
  const char* local=std::getenv("LOCALAPPDATA");
  if(local&&*local)
    DiscoverLocalConfigs(fs::u8path(local),result.names,seen,result.configs);
#endif
  if(!manual_config_folder.empty()) {
    const size_t before=result.configs.size();
    InspectManualFolder(manual_config_folder,seen,result.configs);
    if(result.configs.size()>before)
      result.evidence.push_back("Carpeta INI seleccionada manualmente");
  }
  PrioritizeUE3Configs(result.configs,result.names);
  if(shipping) result.evidence.push_back("Ejecutable Shipping");
  if(packaged) result.evidence.push_back("Contenido empaquetado Unreal");
  if(!result.configs.empty()) result.evidence.push_back("Configuraciones Unreal");
  for(const auto& config:result.configs)
    if(config.source=="LocalAppData") {
      result.evidence.push_back("Configuracion en LocalAppData");
      break;
    }
  if(shipping&&(packaged||!result.configs.empty())) result.confidence="probable";
  else if(shipping||packaged||!result.configs.empty()) result.confidence="possible";
  return result;
}
}
