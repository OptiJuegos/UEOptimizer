#include "engine/EngineDetectionInternal.h"
#include <array>
#include <cstdint>
#include <fstream>
#include <limits>

namespace ueopt {
namespace {
namespace fs=std::filesystem;
constexpr int kImportPoints=85;
uint16_t U16(const unsigned char* p) {
  return uint16_t(p[0])|(uint16_t(p[1])<<8);
}
uint32_t U32(const unsigned char* p) {
  return uint32_t(p[0])|(uint32_t(p[1])<<8)|
    (uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);
}
struct Section {
  std::string name;
  uint32_t rva=0,virtual_size=0,offset=0,size=0;
};
// Read strictly within the original file, not a virtual image; all PE
// offsets and sizes come from untrusted file contents.
bool ReadAt(std::ifstream& input,std::streamoff file_size,
            uint64_t offset,void* destination,size_t size) {
  if(offset>uint64_t(file_size) || size>uint64_t(file_size)-offset)
    return false;
  input.clear();
  input.seekg(std::streamoff(offset));
  return bool(input.read(static_cast<char*>(destination),std::streamsize(size)));
}
bool MapRva(const std::vector<Section>& sections,uint32_t rva,
            uint32_t& file_offset,uint32_t& remaining) {
  for(const auto& section:sections) {
    if(rva<section.rva) continue;
    const uint64_t delta=uint64_t(rva)-section.rva;
    if(delta>=section.size || delta>=std::max(section.virtual_size,section.size))
      continue;
    if(uint64_t(section.offset)+delta>UINT32_MAX) return false;
    file_offset=uint32_t(uint64_t(section.offset)+delta);
    remaining=uint32_t(section.size-delta);
    return true;
  }
  return false;
}
std::string ReadAsciiZ(std::ifstream& input,std::streamoff file_size,
                       uint32_t offset,uint32_t remaining) {
  const size_t size=std::min<size_t>(remaining,128);
  if(size==0) return {};
  char buffer[128]{};
  if(!ReadAt(input,file_size,offset,buffer,size)) return {};
  std::string result;
  for(size_t i=0;i<size;++i) {
    if(buffer[i]==0) return result;
    if(static_cast<unsigned char>(buffer[i])<32 ||
       static_cast<unsigned char>(buffer[i])>126) return {};
    result+=buffer[i];
  }
  return {};
}
std::string ExtractBranch(const std::string& data,size_t position,bool utf16) {
  std::string branch;
  // The branch string ends at NUL, whitespace or punctuation not normally
  // used by Unreal build identifiers. Bound length to avoid binary garbage.
  for(size_t i=position;branch.size()<84 && i<data.size();) {
    const char c=data[i];
    if(!(std::isalnum(static_cast<unsigned char>(c)) ||
         c=='+' || c=='-' || c=='_' || c=='.')) break;
    branch+=c;
    if(utf16) {
      if(i+1>=data.size() || data[i+1]!=0) break;
      i+=2;
    } else ++i;
  }
  // A bare marker included by an unrelated application is not a version.
  const auto last=branch.find_last_of('-');
  if(last==std::string::npos || last+1>=branch.size() ||
     !std::isdigit(static_cast<unsigned char>(branch[last+1]))) return {};
  return branch;
}
void CheckMarkers(const std::string& data,std::vector<bool>& found,
                  std::vector<std::string>& sources,
                  const std::string& section_name,std::string& branch,
                  const EngineDetectionRules& rules) {
  const auto lower=Lower(data);
  for(size_t m=0;m<rules.markers.size();++m) {
    const std::string& needle=rules.markers[m].signature;
    const size_t ascii=lower.find(needle);
    std::string wide;
    wide.reserve(needle.size()*2);
    for(char c:needle) {wide.push_back(c);wide.push_back('\0');}
    const size_t utf16=lower.find(wide);
    if(ascii==std::string::npos && utf16==std::string::npos) continue;
    if(!found[m]) {
      found[m]=true;
      sources[m]=section_name;
    }
    if(rules.markers[m].extract_branch && branch.empty()) {
      if(ascii!=std::string::npos)
        branch=ExtractBranch(data,ascii,false);
      if(branch.empty() && utf16!=std::string::npos)
        branch=ExtractBranch(data,utf16,true);
    }
  }
}
// Parse a real COFF header, optional header and bounded section table.
// Searching only mapped sections ignores installer payloads and overlays.
} // namespace
void InspectExe(const fs::path& path,Scores& scores,EngineDetection& result,
                const EngineDetectionRules& rules) {
  std::ifstream input(path,std::ios::binary|std::ios::ate);
  if(!input) return;
  const auto end=input.tellg();
  if(end<std::streamoff(128)) return;
  std::array<unsigned char,64> header{};
  if(!ReadAt(input,end,0,header.data(),header.size())) return;
  if(header[0]!='M'||header[1]!='Z') return;
  const uint32_t pe_offset=U32(header.data()+0x3c);
  if(pe_offset<64 || pe_offset>1024*1024) return;
  std::array<unsigned char,24> pe{};
  if(!ReadAt(input,end,pe_offset,pe.data(),pe.size()) ||
     pe[0]!='P'||pe[1]!='E'||pe[2]!=0||pe[3]!=0) return;
  const uint16_t machine=U16(pe.data()+4);
  const uint16_t section_count=U16(pe.data()+6);
  const uint16_t optional_size=U16(pe.data()+20);
  if(section_count==0 || section_count>96 ||
     optional_size<2 || optional_size>4096) return;
  std::vector<unsigned char> optional(optional_size);
  if(!ReadAt(input,end,uint64_t(pe_offset)+24,
             optional.data(),optional.size())) return;
  const uint16_t magic=U16(optional.data());
  if(magic!=0x10b && magic!=0x20b) return;
  const uint64_t table_offset=uint64_t(pe_offset)+24+optional_size;
  const uint64_t table_bytes=uint64_t(section_count)*40;
  if(table_offset>uint64_t(end) || table_bytes>uint64_t(end)-table_offset) return;
  std::vector<unsigned char> table(size_t(table_bytes),0);
  if(!ReadAt(input,end,table_offset,table.data(),table.size())) return;
  std::vector<Section> sections;
  for(size_t i=0;i<section_count;++i) {
    const unsigned char* s=table.data()+i*40;
    size_t name_len=0;
    while(name_len<8 && s[name_len]!=0) ++name_len;
    const std::string name(reinterpret_cast<const char*>(s),name_len);
    const uint32_t raw_size=U32(s+16);
    const uint32_t raw_offset=U32(s+20);
    const uint32_t rva=U32(s+12);
    const uint32_t virtual_size=U32(s+8);
    if(name.empty()) continue;
    if(result.pe_sections.size()<24) result.pe_sections.push_back(name);
    if(raw_size && uint64_t(raw_offset)+raw_size<=uint64_t(end))
      sections.push_back({name,rva,virtual_size,raw_offset,raw_size});
  }
  if(sections.empty()) return;
  result.valid_pe=true;
  result.pe_architecture=machine==0x14c?rules.Get("architecture.x86"):
    machine==0x8664?rules.Get("architecture.x64"):
    machine==0xaa64?rules.Get("architecture.arm64"):rules.Get("architecture.unknown");
  // Imported module names are metadata, not proof by themselves.
  const size_t directory_offset=(magic==0x10b)?96:112;
  if(optional.size()>=directory_offset+16) {
    const uint32_t import_rva=U32(optional.data()+directory_offset+8);
    uint32_t descriptor=0,available=0;
    if(import_rva && MapRva(sections,import_rva,descriptor,available)) {
      for(uint32_t i=0;i<96 && uint64_t(i+1)*20<=available;++i) {
        std::array<unsigned char,20> item{};
        if(!ReadAt(input,end,uint64_t(descriptor)+i*20,item.data(),item.size()))
          break;
        const uint32_t name_rva=U32(item.data()+12);
        if(name_rva==0) break;
        uint32_t name_offset=0,name_available=0;
        if(!MapRva(sections,name_rva,name_offset,name_available)) continue;
        const auto dll=Lower(ReadAsciiZ(input,end,name_offset,name_available));
        if(dll.empty()) continue;
        if(std::find(result.imported_dlls.begin(),result.imported_dlls.end(),dll)==
           result.imported_dlls.end()) result.imported_dlls.push_back(dll);
        if(dll.find(rules.Get("import.ue4.prefix"))==0)
          scores.Add(scores.ue4,kImportPoints,
                     rules.Get("evidence.import.ue4"));
        if(dll==rules.Get("import.ue5.exact") ||
           dll.find(rules.Get("import.ue5.prefix"))==0)
          scores.Add(scores.ue5,kImportPoints,
                     rules.Get("evidence.import.ue5"));
      }
    }
  }

  std::vector<bool> found(rules.markers.size(),false);
  std::vector<std::string> sources(rules.markers.size());
  // Prioritize readonly data/resources where engine build strings live;
  // reading executable code or overlays is less useful and can be misleading.
  std::stable_sort(sections.begin(),sections.end(),[](const Section& a,const Section& b){
    const auto priority=[](const std::string& name){
      if(name==".rdata" || name==".rodata") return 0;
      if(name==".data" || name==".rsrc") return 1;
      if(name==".text") return 3;
      return 2;
    };
    return priority(a.name)<priority(b.name);
  });
  constexpr uint64_t scan_limit=40ull*1024*1024;
  uint64_t scanned=0;
  const auto read_range=[&](uint64_t start,uint64_t length,
                            const std::string& section_name) {
    input.clear();
    input.seekg(std::streamoff(start));
    std::string previous;
    constexpr size_t chunk=64*1024;
    std::string bytes(chunk,'\0');
    while(length>0 && input) {
      const size_t size=size_t(std::min<uint64_t>(length,chunk));
      input.read(&bytes[0],std::streamsize(size));
      const size_t count=size_t(input.gcount());
      if(!count) break;
      std::string sample=previous+bytes.substr(0,count);
      CheckMarkers(sample,found,sources,section_name,result.build_branch,rules);
      previous=sample.substr(sample.size()-std::min<size_t>(sample.size(),96));
      length-=count;
    }
  };
  for(const auto& section:sections) {
    const uint64_t remaining=scan_limit-scanned;
    if(!remaining) break;
    const uint64_t allowance=std::min<uint64_t>(section.size,remaining);
    if(allowance<=32ull*1024*1024) {
      read_range(section.offset,allowance,section.name);
    } else {
      const uint64_t head=32ull*1024*1024;
      read_range(section.offset,head,section.name);
      read_range(uint64_t(section.offset)+section.size-(allowance-head),
                 allowance-head,section.name);
    }
    scanned+=allowance;
  }
  for(size_t i=0;i<rules.markers.size();++i) {
    if(!found[i]) continue;
    const auto& m=rules.markers[i];
    const std::string evidence=m.description+" ["+sources[i]+"]";
    if(m.generation==UnrealGeneration::UE3) scores.Add(scores.ue3,m.points,evidence);
    if(m.generation==UnrealGeneration::UE4) scores.Add(scores.ue4,m.points,evidence);
    if(m.generation==UnrealGeneration::UE5) scores.Add(scores.ue5,m.points,evidence);
    if(m.generation==UnrealGeneration::UE4OrUE5) scores.Add(scores.modern,m.points,evidence);
  }
}

} // namespace ueopt
