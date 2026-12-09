#include "GameConfigDiscoveryInternal.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <set>
#include <system_error>

namespace ueopt::game_scan {
namespace fs=std::filesystem;
std::string Lower(std::string value) {
  std::transform(value.begin(),value.end(),value.begin(),[](unsigned char c){return char(std::tolower(c));});
  return value;
}
static std::string Trim(const std::string& value) {
  auto start=value.find_first_not_of(" \r\n\t");
  if(start==std::string::npos) return {};
  auto end=value.find_last_not_of(" \r\n\t");
  return value.substr(start,end-start+1);
}
bool IsFile(const fs::path& value) {std::error_code ec;return fs::is_regular_file(value,ec);}
bool IsDir(const fs::path& value) {std::error_code ec;return fs::is_directory(value,ec);}
static std::vector<Setting> ReadSettings(const fs::path& path,bool ue3_only=false) {
  static const std::set<std::string> relevant={
    "busevsync","resolutionsizex","resolutionsizey","fullscreenmode","preferredfullscreenmode",
    "frameratelimit","sg.viewdistancequality","sg.antialiasingquality","sg.shadowquality",
    "sg.postprocessquality","sg.texturequality","sg.effectsquality","sg.foliagequality",
    "sg.shadingquality","sg.globalilluminationquality","sg.reflectionquality","r.screenpercentage",
    "r.vsync","r.shadowquality","r.motionblurquality","r.defaultfeature.motionblur",
    "r.bloomquality","r.ambientocclusionlevels","r.ssr.quality","r.maxfps"
    ,"dynamicshadows","motionblur","bloom","ambientocclusion",
    "ballowpostprocessfxaa","ballowlightshafts","screenpercentage","maxanisotropy",
    "bsmoothframerate","maxsmoothedframerate",
    "dynamiclights","ballowhighqualitymaterials","particlelodbias",
    "speedtreeleaves","staticdecals",
    "ballowdetailshadows","ballowtranslucency",
    "ballowparticleshadows","compositedynamiclights","advanceddepthoffield",
    "ballowpostprocessing","filtereddistortion"
  };
  std::vector<Setting> result;std::ifstream input(path,std::ios::binary);
  std::string line,section;int count=0;
  while(std::getline(input,line)&&++count<=100000) {
    if(count==1&&line.size()>=3&&
       (unsigned char)line[0]==0xef&&(unsigned char)line[1]==0xbb&&(unsigned char)line[2]==0xbf)
      line.erase(0,3);
    line=Trim(line);
    if(line.empty()||line[0]==';'||line[0]=='#') continue;
    if(line.front()=='['&&line.back()==']'){section=line.substr(1,line.size()-2);continue;}
    if(ue3_only && Lower(section)!="systemsettings")continue;
    const auto eq=line.find('=');
    if(eq==std::string::npos) continue;
    Setting item{section,Trim(line.substr(0,eq)),Trim(line.substr(eq+1))};
    if(relevant.count(Lower(item.key))) result.push_back(std::move(item));
  }
  return result;
}
void Collect(const fs::path& path,const char* category,const char* source,
             std::set<fs::path>& seen,std::vector<Config>& configs) {
  const auto normalized=path.lexically_normal();
  if(!IsFile(normalized))return;
  if(!seen.insert(normalized).second) {
    // An explicitly chosen INI folder must remain selectable even when its
    // files were already found automatically earlier in the same scan.
    if(std::string(source)=="Seleccion manual") {
      for(auto& config:configs)
        if(config.path==normalized && config.category==category)
          config.source=source;
    }
    return;
  }
  configs.push_back({normalized,category,source,
    ReadSettings(normalized,std::string(category)=="UE3 SystemSettings")});
}
void DiscoverInstalledConfigs(const fs::path& root,bool include_ue3,
                              std::set<fs::path>& seen,
                              std::vector<Config>& configs) {
  if(!IsDir(root))return;
  CheckConfig(root,"Instalacion",seen,configs);
  if(include_ue3)CheckUE3Folder(root,"Instalacion",seen,configs);
  // The executable may be under Binaries/Win64 while its INIs live in an
  // adjacent game-data directory (possibly behind another container folder).
  // Only visit direct children here; CheckUE3Folder inspects their immediate
  // Config children. Never recursively scan a drive or game library.
  std::error_code ec;int count=0;
  for(fs::directory_iterator it(root,fs::directory_options::skip_permission_denied,ec),end;
      !ec && it!=end && count++<80;it.increment(ec)) {
    if(!it->is_directory(ec)||it->is_symlink(ec))continue;
    const auto child=it->path();
    CheckConfig(child,"Instalacion",seen,configs);
    if(include_ue3)CheckUE3Folder(child,"Instalacion",seen,configs);
  }
}
// Los nombres de carpeta comerciales suelen diferir del EXE: por ejemplo
// "GTA San Andreas - The Definitive Edition" frente a "GTA San Andreas Definitive Edition".
// Quitar solo articulos y separadores conserva los identificadores distintivos.
static std::string NameKey(const std::string& name) {
  std::string key,word;
  const auto flush=[&]() {
    if(word!="the" && word!="a" && word!="an") key+=word;
    word.clear();
  };
  for(unsigned char c:Lower(name)) {
    if(c>='a'&&c<='z') word+=char(c);
    else if(c>='0'&&c<='9') word+=char(c);
    else if(c<128) flush();
  }
  flush();
  return key;
}
int CandidateScore(const std::string& folder,const std::vector<std::string>& names) {
  const auto candidate=NameKey(folder);
  if(candidate.size()<6) return 0;
  int score=0;
  for(const auto& name:names) {
    const auto key=NameKey(name);
    if(key.size()<6) continue;
    if(key==candidate) score=std::max(score,100);
    // Install directories sometimes append a distribution/mod suffix while
    // the game writes settings under its original commercial title:
    // 'Outlast Opti V2' -> Documents/My Games/Outlast. Do not interpret a
    // numeral or a sequel name ('Outlast 2', 'Outlast Trials') as a suffix.
    else if(key.size()>candidate.size() && candidate.size()>=6 &&
            key.compare(0,candidate.size(),candidate)==0) {
      const auto suffix=key.substr(candidate.size());
      for(const char* modifier:{"opti","optimized","modded","portable","repack"}) {
        if(suffix.compare(0,std::char_traits<char>::length(modifier),modifier)==0) {
          score=std::max(score,85);
          break;
        }
      }
    }
    else if(key.size()>=9 && candidate.find(key)!=std::string::npos)
      score=std::max(score,70);
    else if(candidate.size()>=9 && key.find(candidate)!=std::string::npos)
      score=std::max(score,65);
  }
  return score;
}
} // namespace ueopt::game_scan
