#include "engine/EngineDetectionRules.h"
#include "common/FlatJson.h"
#include <algorithm>
#include <array>
#include <cctype>
#include <stdexcept>
#include <utility>
#include <windows.h>

namespace ueopt {
namespace {
EngineDetectionRules current;
bool loaded=false;
// Marker slots are defined by marker.N; adding a marker requires a C++ weight.
constexpr std::array<int,10> kMarkerPoints{{100,92,72,100,94,65,100,94,65,35}};
int ReadInt(const std::string& text,int lower,int upper) {
  if(text.empty() || !std::all_of(text.begin(),text.end(),
     [](unsigned char c){return std::isdigit(c)!=0;}))
    throw std::runtime_error("Expected decimal JSON value: "+text);
  const long parsed=std::stol(text);
  if(parsed<lower || parsed>upper)
    throw std::runtime_error("Out-of-range JSON value: "+text);
  return int(parsed);
}
bool SafeRelativePath(const std::string& name) {
  if(name.empty() || name.size()>128 || name[0]=='/' || name[0]=='\\') return false;
  std::string part;
  for(unsigned char ch:name) {
    if(ch=='/' || ch=='\\') {
      if(part.empty() || part=="." || part=="..") return false;
      part.clear();
    } else if((ch>='a' && ch<='z') || (ch>='A' && ch<='Z') ||
              (ch>='0' && ch<='9') || ch=='_' || ch=='-' || ch=='.') {
      part+=char(ch);
    } else return false;
  }
  return !part.empty() && part!="." && part!="..";
}
UnrealGeneration ReadGeneration(const std::string& name) {
  if(name=="UE3") return UnrealGeneration::UE3;
  if(name=="UE4") return UnrealGeneration::UE4;
  if(name=="UE5") return UnrealGeneration::UE5;
  if(name=="UE4OrUE5") return UnrealGeneration::UE4OrUE5;
  throw std::runtime_error("Invalid engine generation in rules: "+name);
}
void Validate(EngineDetectionRules& rules) {
  const int count=ReadInt(rules.Get("marker.count"),1,48);
  if(size_t(count)!=kMarkerPoints.size())
    throw std::runtime_error("Unsupported detection marker count");
  rules.markers.reserve(size_t(count));
  for(int i=0;i<count;++i) {
    const std::string base="marker."+std::to_string(i)+".";
    const auto& signature=rules.Get((base+"signature").c_str());
    if(signature.size()<4 || signature.size()>80 ||
       !std::all_of(signature.begin(),signature.end(),[](unsigned char c){
         return c>=32 && c<=126 && c==std::tolower(c);
       }))
      throw std::runtime_error("Invalid marker signature at index "+std::to_string(i));
    EngineMarker marker;
    marker.signature=signature;
    marker.generation=ReadGeneration(rules.Get((base+"generation").c_str()));
    marker.points=kMarkerPoints[size_t(i)];
    marker.description=rules.Get((base+"description").c_str());
    if(marker.description.empty() || marker.description.size()>256 ||
       std::any_of(rules.markers.begin(),rules.markers.end(),
         [&](const EngineMarker& previous){return previous.signature==signature;}))
      throw std::runtime_error("Invalid or duplicate marker at index "+std::to_string(i));
    const auto& branch=rules.Get((base+"branch").c_str());
    if(branch!="true" && branch!="false")
      throw std::runtime_error("Invalid marker branch flag");
    marker.extract_branch=(branch=="true");
    rules.markers.push_back(std::move(marker));
  }
  for(const char* key:{"import.ue4.prefix","import.ue5.prefix","import.ue5.exact",
                       "evidence.import.ue4","evidence.import.ue5",
                       "evidence.cooked.package","evidence.cooked.folder",
                       "evidence.cooked.textures","evidence.modern.pak",
                       "evidence.modern.iostore","evidence.build.ue4",
                       "evidence.build.ue5","evidence.conflict.ue3",
                       "evidence.conflict.modern","architecture.x86",
                       "architecture.x64","architecture.arm64","architecture.unknown",
                       "generation.ue3","generation.ue4","generation.ue5",
                       "generation.modern","generation.unknown",
                       "verdict.invalid","verdict.unconfirmed","verdict.possible",
                       "verdict.probable","verdict.strong","verdict.unknown"}) {
    const auto& value=rules.Get(key);
    if(value.empty() || value.size()>512)
      throw std::runtime_error(std::string("Invalid rule text: ")+key);
  }
  for(const char* key:{"path.cooked.0","path.cooked.1","path.modern.content",
                       "path.build.version","path.binaries"}) {
    if(!SafeRelativePath(rules.Get(key)))
      throw std::runtime_error(std::string("Unsafe rule path: ")+key);
  }
  for(const char* key:{"extension.upk","extension.tfc","extension.pak",
                       "extension.utoc","extension.ucas"}) {
    const auto& ext=rules.Get(key);
    if(ext.size()<2 || ext.size()>12 || ext[0]!='.' ||
       !std::all_of(ext.begin()+1,ext.end(),
          [](unsigned char ch){return ch>='a' && ch<='z';}))
      throw std::runtime_error(std::string("Invalid extension: ")+key);
  }
  for(const char* key:{"import.ue4.prefix","import.ue5.prefix","import.ue5.exact"}) {
    const auto& name=rules.Get(key);
    if(name.size()>60 ||
       !std::all_of(name.begin(),name.end(),[](unsigned char ch){
         return (ch>='a'&&ch<='z') || (ch>='0'&&ch<='9') ||
                ch=='-' || ch=='.';
       }))
      throw std::runtime_error(std::string("Invalid import pattern: ")+key);
  }
}
}

const std::string& EngineDetectionRules::Get(const char* key) const {
  const auto it=entries.find(key);
  if(it==entries.end()) throw std::runtime_error(std::string("Missing detection rule: ")+key);
  return it->second;
}
std::string EngineDetectionRules::Format(const char* key,const std::string& parameter) const {
  std::string value=Get(key);
  const auto pos=value.find("{0}");
  if(pos!=std::string::npos) value.replace(pos,3,parameter);
  return value;
}
bool LoadEngineDetectionRules(const std::filesystem::path& path,std::string* error) {
  EngineDetectionRules next;
  if(!LoadFlatJson(path,next.entries,error)) return false;
  try {
    Validate(next);
  } catch(const std::exception& e) {
    if(error) *error=e.what();
    return false;
  }
  current=std::move(next);
  loaded=true;
  if(error) error->clear();
  return true;
}
bool LoadEngineDetectionRulesContent(const std::string& json,std::string* error) {
  EngineDetectionRules next;
  if(!LoadFlatJsonContent(json,next.entries,error))return false;
  try {
    Validate(next);
  } catch(const std::exception& e) {
    if(error)*error=e.what();
    return false;
  }
  current=std::move(next);
  loaded=true;
  if(error)error->clear();
  return true;
}
bool LoadEngineDetectionRulesFromExecutable(std::string* error) {
  wchar_t module[32768]{};
  const DWORD length=GetModuleFileNameW(nullptr,module,32768);
  if(!length || length>=32768) {
    if(error) *error="Cannot determine executable path";
    return false;
  }
  return LoadEngineDetectionRules(
    std::filesystem::path(module).parent_path()/L"engine-detection.json",error);
}
const EngineDetectionRules* ActiveEngineDetectionRules() {
  return loaded?&current:nullptr;
}
}
