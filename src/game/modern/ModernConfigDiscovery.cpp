#include "game/GameConfigDiscoveryInternal.h"
#include "ModernConfigPaths.h"
#include <algorithm>
#include <set>
#include <system_error>

namespace ueopt::game_scan {
namespace fs=std::filesystem;
namespace {
bool HasRuntimeIni(const fs::path& folder) {
  return IsFile(folder/"Engine.ini") || IsFile(folder/"GameUserSettings.ini") ||
         IsFile(folder/"Scalability.ini");
}
bool PlainDirectory(const fs::path& folder) {
  std::error_code ec;
  const auto status=fs::symlink_status(folder,ec);
  return !ec && fs::is_directory(status) && !fs::is_symlink(status);
}
void CollectRuntime(const fs::path& dir,const char* source,
    std::set<fs::path>& seen,std::vector<Config>& configs) {
  Collect(dir/"Engine.ini","Engine",source,seen,configs);
  Collect(dir/"GameUserSettings.ini","GameUserSettings",source,seen,configs);
  Collect(dir/"Scalability.ini","Scalability",source,seen,configs);
}
// Only inspect immediate directories of a configuration root, never
// recursively search a drive. Platform names are not an allowlist.
std::vector<fs::path> RuntimeChildren(const fs::path& root) {
  std::vector<fs::path> folders;
  if(!PlainDirectory(root))return folders;
  // Preserve the standard platform order even when enumeration is capped.
  for(const char* platform:{"WindowsNoEditor","Windows","PC","WindowsClient","WindowsGDK"}) {
    const auto dir=root/platform;
    if(PlainDirectory(dir) && HasRuntimeIni(dir))folders.push_back(dir);
  }
  std::error_code ec;
  size_t count=0;
  for(fs::directory_iterator it(root,fs::directory_options::skip_permission_denied,ec),end;
      !ec && it!=end && count++<128;it.increment(ec)) {
    const auto dir=it->path();
    if(!PlainDirectory(dir) || !HasRuntimeIni(dir))continue;
    const auto name=modern_config::Name(dir);
    if(std::any_of(folders.begin(),folders.end(),[&](const fs::path& found) {
         return modern_config::Name(found)==name;
       }))continue;
    folders.push_back(dir);
  }
  std::sort(folders.begin(),folders.end(),[](const fs::path& a,const fs::path& b) {
    const int left=modern_config::PlatformPriority(a),right=modern_config::PlatformPriority(b);
    return left!=right?left>right:a<b;
  });
  return folders;
}
std::vector<fs::path> SavedConfigFolders(const fs::path& base) {
  const auto root=base/"Saved"/"Config";
  if(!PlainDirectory(root))return {};
  auto folders=RuntimeChildren(root);
  if(HasRuntimeIni(root))folders.push_back(root);
  return folders;
}
}
void CheckConfig(const fs::path& base,const char* source,std::set<fs::path>& seen,
                 std::vector<Config>& configs) {
  for(const auto& dir:SavedConfigFolders(base))
    CollectRuntime(dir,source,seen,configs);
  Collect(base/"Config"/"DefaultEngine.ini","Engine","Predeterminado",seen,configs);
  Collect(base/"Config"/"DefaultGameUserSettings.ini","GameUserSettings","Predeterminado",seen,configs);
  Collect(base/"Config"/"DefaultScalability.ini","Scalability","Predeterminado",seen,configs);
}
static bool HasRecognizedIni(const fs::path& base) {
  if(!SavedConfigFolders(base).empty())return true;
  return IsFile(base/"Config"/"DefaultEngine.ini") ||
         IsFile(base/"Config"/"DefaultGameUserSettings.ini") ||
         IsFile(base/"Config"/"DefaultScalability.ini");
}
struct LocalCandidate {
  fs::path path;
  int score;
};
// Solo dos niveles bajo LOCALAPPDATA. Nunca se recorren directorios recursivos
// de usuarios, caches o instalaciones ajenas: se comparan los nombres antes
// de abrir las rutas conocidas de Saved/Config.
void DiscoverLocalConfigs(const fs::path& local,
                          const std::vector<std::string>& names,
                          std::set<fs::path>& seen,
                          std::vector<Config>& configs) {
  if(!IsDir(local)) return;
  std::error_code ec;
  std::vector<LocalCandidate> candidates;
  size_t folders=0;
  for(fs::directory_iterator it(local,fs::directory_options::skip_permission_denied,ec),end;
      !ec&&it!=end&&folders++<1500;it.increment(ec)) {
    if(!it->is_directory(ec) || it->is_symlink(ec)) continue;
    const auto parent=it->path();
    const int parent_score=CandidateScore(Utf8(parent.filename()),names);
    if(parent_score>=65 && HasRecognizedIni(parent))
      candidates.push_back({parent,parent_score});
    std::error_code child_ec;
    size_t children=0;
    for(fs::directory_iterator child(parent,fs::directory_options::skip_permission_denied,child_ec),child_end;
        !child_ec&&child!=child_end&&children++<200;child.increment(child_ec)) {
      if(!child->is_directory(child_ec)||child->is_symlink(child_ec)) continue;
      const int score=CandidateScore(Utf8(child->path().filename()),names);
      if(score>=65 && HasRecognizedIni(child->path()))
        candidates.push_back({child->path(),score});
    }
  }
  int best=0;
  for(const auto& c:candidates) best=std::max(best,c.score);
  if(best<65) return;
  // Si existen coincidencias exactas, descartamos coincidencias parciales:
  // evita, por ejemplo, asociar otra edicion de la misma franquicia.
  for(const auto& c:candidates) {
    if(c.score<best) continue;
    CheckConfig(c.path,"LocalAppData",seen,configs);
  }
}
void InspectManualFolder(const fs::path& selected,std::set<fs::path>& seen,
                         std::vector<Config>& configs) {
  if(!PlainDirectory(selected)) return;
  // La carpeta puede ser la raiz del proyecto, Saved/Config o una carpeta
  // concreta de plataforma; no es necesario adivinar el nombre del juego.
  // If the user selected the actual INI directory, do not promote any child
  // directories to manual destinations as well.
  if(HasRuntimeIni(selected)) {
    CollectRuntime(selected,"Seleccion manual",seen,configs);
    return;
  }
  CheckConfig(selected,"Seleccion manual",seen,configs);
  for(const auto& dir:RuntimeChildren(selected))
    CollectRuntime(dir,"Seleccion manual",seen,configs);
}
} // namespace ueopt::game_scan
