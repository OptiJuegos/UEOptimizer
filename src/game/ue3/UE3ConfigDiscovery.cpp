#include "game/GameConfigDiscoveryInternal.h"
#include <algorithm>
#include <cstdlib>
#include <set>
#include <system_error>
#ifdef _WIN32
#include <windows.h>
#include <shlobj.h>
#endif

namespace ueopt::game_scan {
namespace fs=std::filesystem;
// UE3 uses title-prefixed INIs (Outlast: OLSystemSettings.ini,
// OLEngine.ini) rather than UE4/5's Engine.ini / GameUserSettings.ini.
static void CheckUE3ConfigFolder(const fs::path& folder,const char* source,
                          std::set<fs::path>& seen,std::vector<Config>& configs) {
  std::error_code ec;
  if(!IsDir(folder) || Lower(Utf8(folder.filename()))!="config" ||
     fs::is_symlink(folder,ec))return;
  std::vector<fs::path> settings_files,engine_files;
  ec.clear();
  int count=0;
  for(fs::directory_iterator it(folder,fs::directory_options::skip_permission_denied,ec),end;
      !ec && it!=end && count++<100;it.increment(ec)) {
    if(!it->is_regular_file(ec) || it->is_symlink(ec))continue;
    const auto name=Lower(Utf8(it->path().filename()));
    const bool settings=name.size()>=18 &&
      name.compare(name.size()-18,18,"systemsettings.ini")==0;
    const bool engine=name.size()>=10 && name.compare(name.size()-10,10,"engine.ini")==0;
    if(settings)settings_files.push_back(it->path());
    else if(engine)engine_files.push_back(it->path());
  }
  // Never choose a Default* template before the game's actual settings.
  // QtUE3Page uses the first discovered SystemSettings file by default.
  const auto order=[](const fs::path& left,const fs::path& right) {
    const auto a=Lower(Utf8(left.filename()));
    const auto b=Lower(Utf8(right.filename()));
    const bool a_default=a.compare(0,7,"default")==0;
    const bool b_default=b.compare(0,7,"default")==0;
    return a_default==b_default?a<b:!a_default;
  };
  std::sort(settings_files.begin(),settings_files.end(),order);
  std::sort(engine_files.begin(),engine_files.end(),order);
  for(const auto& path:settings_files)
    Collect(path,"UE3 SystemSettings",source,seen,configs);
  for(const auto& path:engine_files)
    Collect(path,"UE3 Engine",source,seen,configs);
}
void CheckUE3Folder(const fs::path& root,const char* source,
                    std::set<fs::path>& seen,std::vector<Config>& configs) {
  if(!IsDir(root))return;
  CheckUE3ConfigFolder(root,source,seen,configs);
  CheckUE3ConfigFolder(root/"Config",source,seen,configs);
  std::error_code ec;int count=0;
  for(fs::directory_iterator it(root,fs::directory_options::skip_permission_denied,ec),end;
      !ec && it!=end && count++<50;it.increment(ec)) {
    if(!it->is_directory(ec) || it->is_symlink(ec))continue;
    // UE3 projects are not required to end in 'Game'. Recognized files
    // inside Config provide the evidence instead of the folder's name.
    CheckUE3ConfigFolder(it->path()/"Config",source,seen,configs);
  }
}
void DiscoverUE3Documents(const std::vector<std::string>& names,std::set<fs::path>& seen,
                          std::vector<Config>& configs,const fs::path& documents_override) {
  std::vector<fs::path> documents;
  const auto add_documents=[&](const fs::path& path) {
    if(path.empty())return;
    const auto normalized=path.lexically_normal();
    if(std::find(documents.begin(),documents.end(),normalized)==documents.end())
      documents.push_back(normalized);
  };
  if(!documents_override.empty())add_documents(documents_override);
  else {
#ifdef _WIN32
    // The user may redirect Documents through OneDrive or the Windows shell.
    // USERPROFILE/Documents alone does not cover that case.
    wchar_t known[MAX_PATH]={};
    if(SUCCEEDED(SHGetFolderPathW(nullptr,CSIDL_PERSONAL,nullptr,
                                  SHGFP_TYPE_CURRENT,known)))
      add_documents(fs::path(known));
    if(const wchar_t* home=_wgetenv(L"USERPROFILE"))
      if(*home)add_documents(fs::path(home)/L"Documents");
    for(const wchar_t* env:{L"OneDrive",L"OneDriveConsumer",L"OneDriveCommercial"})
      if(const wchar_t* value=_wgetenv(env))
        if(*value)add_documents(fs::path(value)/L"Documents");
#else
    if(const char* home=std::getenv("HOME"))
      if(*home)add_documents(fs::path(home)/"Documents");
#endif
  }
  for(const auto& documents_root:documents) {
    const fs::path games=documents_root/"My Games";
    if(!IsDir(games))continue;
    std::error_code ec;int count=0;
    for(fs::directory_iterator it(games,fs::directory_options::skip_permission_denied,ec),end;
        !ec && it!=end && count++<300;it.increment(ec)) {
      if(!it->is_directory(ec)||it->is_symlink(ec))continue;
      if(CandidateScore(Utf8(it->path().filename()),names)>=65)
        CheckUE3Folder(it->path(),"Documentos / My Games",seen,configs);
    }
  }
}
} // namespace ueopt::game_scan
