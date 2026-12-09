#include "engine/EngineDetectionInternal.h"
#include <array>
#include <fstream>
#include <system_error>

namespace ueopt {
namespace {
namespace fs=std::filesystem;
constexpr int kMultipleUpkPoints=78;
constexpr int kSingleUpkPoints=65;
constexpr int kTfcPoints=8;
constexpr int kCookedFolderPoints=23;
constexpr int kPakPoints=40;
constexpr int kIoStorePoints=45;
constexpr int kBuildVersionPoints=85;
bool IsDirectory(const fs::path& path) {
  std::error_code ec;
  return fs::is_directory(path,ec) && !fs::is_symlink(path,ec);
}
struct Packages {int upk=0,tfc=0,pak=0,utoc=0,ucas=0;};
Packages CountPackages(const fs::path& directory,const EngineDetectionRules& rules) {
  Packages result;
  if(!IsDirectory(directory)) return result;
  std::error_code ec;
  int scanned=0;
  for(fs::directory_iterator it(directory,fs::directory_options::skip_permission_denied,ec),last;
      !ec&&it!=last && scanned++<250;it.increment(ec)) {
    if(!it->is_regular_file(ec) || it->is_symlink(ec)) continue;
    const auto ext=Lower(it->path().extension().string());
    if(ext==rules.Get("extension.upk")) ++result.upk;
    else if(ext==rules.Get("extension.tfc")) ++result.tfc;
    else if(ext==rules.Get("extension.pak")) ++result.pak;
    else if(ext==rules.Get("extension.utoc")) ++result.utoc;
    else if(ext==rules.Get("extension.ucas")) ++result.ucas;
  }
  return result;
}
void CheckCooked(const fs::path& root,Scores& scores,const EngineDetectionRules& rules) {
  for(const char* key:{"path.cooked.0","path.cooked.1"}) {
    const auto& name=rules.Get(key);
    const auto folder=root/name;
    const auto packages=CountPackages(folder,rules);
    if(packages.upk) {
      scores.Add(scores.ue3,packages.upk>=2?kMultipleUpkPoints:kSingleUpkPoints,
        rules.Format("evidence.cooked.package",name));
      if(packages.tfc)
        scores.Add(scores.ue3,kTfcPoints,
                   rules.Get("evidence.cooked.textures"));
    } else if(IsDirectory(folder)) {
      scores.Add(scores.ue3,kCookedFolderPoints,
                 rules.Format("evidence.cooked.folder",name));
    }
  }
}
void CheckModern(const fs::path& root,Scores& scores,const EngineDetectionRules& rules) {
  const auto paks=CountPackages(root/fs::u8path(rules.Get("path.modern.content")),rules);
  if(paks.pak) {
    scores.packaged_content=true;
    scores.Add(scores.modern,kPakPoints,
               rules.Get("evidence.modern.pak"));
  }
  if(paks.utoc && paks.ucas) {
    scores.packaged_content=true;
    scores.Add(scores.modern,kIoStorePoints,
               rules.Get("evidence.modern.iostore"));
  }
}
int ReadBuildMajorVersion(const fs::path& root,const EngineDetectionRules& rules) {
  const auto file=root/fs::u8path(rules.Get("path.build.version"));
  std::error_code ec;
  if(!fs::is_regular_file(file,ec) || ec || fs::is_symlink(file,ec)) return 0;
  std::ifstream input(file,std::ios::binary|std::ios::ate);
  if(!input) return 0;
  const auto size=input.tellg();
  if(size<=0 || size>std::streamoff(8192)) return 0;
  std::string contents(size_t(size),'\0');
  input.seekg(0);
  if(!input.read(&contents[0],size)) return 0;
  // Only interpret the exact numeric MajorVersion JSON field. A filename,
  // folder name or an unrelated launcher must not imply an engine version.
  const std::string key="\"MajorVersion\"";
  auto pos=contents.find(key);
  if(pos==std::string::npos) return 0;
  pos+=key.size();
  const auto skip_space=[&]() {
    while(pos<contents.size() && std::isspace(static_cast<unsigned char>(contents[pos]))) ++pos;
  };
  skip_space();
  if(pos==contents.size() || contents[pos++]!=':') return 0;
  skip_space();
  if(pos==contents.size() || (contents[pos]!='4' && contents[pos]!='5')) return 0;
  const int major=contents[pos++]-'0';
  if(pos<contents.size() && std::isdigit(static_cast<unsigned char>(contents[pos])))
    return 0;
  skip_space();
  if(pos==contents.size() || (contents[pos]!=',' && contents[pos]!='}')) return 0;
  return major;
}
} // namespace
void InspectInstall(const fs::path& executable,Scores& scores,
                    const EngineDetectionRules& rules) {
  auto root=executable.parent_path();
  for(int depth=0;depth<4 && !root.empty();++depth) {
    CheckCooked(root,scores,rules);
    CheckModern(root,scores,rules);
    if(depth==0) {
      // Packaged launchers such as HelloNeighbor.exe reside alongside a
      // matching HelloNeighbor/Content/Paks directory. The actual Shipping
      // executable lives deeper under HelloNeighbor/Binaries/Win64.
      const auto named_game_folder=root/executable.stem();
      if(IsDirectory(named_game_folder)) CheckModern(named_game_folder,scores,rules);
    }
    // Stronger evidence for the engine generation comes from an actual
    // packaged game's version metadata, not from the .pak suffix alone.
    if(scores.packaged_content) {
      const int major=ReadBuildMajorVersion(root,rules);
      if(major==4)
        scores.Add(scores.ue4,kBuildVersionPoints,
                   rules.Get("evidence.build.ue4"));
      else if(major==5)
        scores.Add(scores.ue5,kBuildVersionPoints,
                   rules.Get("evidence.build.ue5"));
    }
    // A UE3 installation often stores packages under WillowGame,
    // UDKGame, etc., while the EXE lives under Binaries/Win32.
    if(IsDirectory(root/fs::u8path(rules.Get("path.binaries")))) {
      std::error_code ec;
      int scanned=0;
      for(fs::directory_iterator it(root,fs::directory_options::skip_permission_denied,ec),last;
          !ec&&it!=last&&scanned++<75;it.increment(ec)) {
        if(it->is_directory(ec) && !it->is_symlink(ec)) {
          CheckCooked(it->path(),scores,rules);
          CheckModern(it->path(),scores,rules);
        }
      }
    }
    if(root==root.parent_path()) break;
    root=root.parent_path();
  }
}

} // namespace ueopt
