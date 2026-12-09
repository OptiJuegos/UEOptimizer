#include "GameLibrary.h"
#include <windows.h>
#include <shellapi.h>
#include <gdiplus.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include <cwctype>
#include <fstream>
#include <utility>

namespace fs=std::filesystem;
namespace ueopt {
namespace {
bool Fail(std::string* error,const std::string& value) {
  if(error) *error=value;
  return false;
}
fs::path DataDir() {
  wchar_t buffer[32768]={};
  const DWORD len=GetEnvironmentVariableW(L"LOCALAPPDATA",buffer,32768);
  if(len && len<32768) return fs::path(buffer)/L"UEOptimizer";
  return {};
}
std::wstring LowerPath(const fs::path& path) {
  std::wstring value=path.lexically_normal().wstring();
  std::transform(value.begin(),value.end(),value.begin(),
                 [](wchar_t c){return wchar_t(towlower(c));});
  return value;
}
std::string Encode(const std::string& text) {
  const char* hex="0123456789ABCDEF";
  std::string out;
  for(unsigned char c:text) {
    if(c=='%' || c=='\t' || c=='\r' || c=='\n') {
      out+='%';out+=hex[c>>4];out+=hex[c&15];
    } else out+=char(c);
  }
  return out;
}
std::string Decode(const std::string& text) {
  auto digit=[](char c)->int {
    if(c>='0'&&c<='9') return c-'0';
    if(c>='A'&&c<='F') return c-'A'+10;
    if(c>='a'&&c<='f') return c-'a'+10;
    return -1;
  };
  std::string out;
  for(size_t i=0;i<text.size();++i) {
    if(text[i]=='%'&&i+2<text.size()) {
      const int a=digit(text[i+1]),b=digit(text[i+2]);
      if(a>=0&&b>=0) {out+=char(a*16+b);i+=2;continue;}
    }
    out+=text[i];
  }
  return out;
}
std::wstring IconHash(const fs::path& exe) {
  uint64_t h=14695981039346656037ull;
  for(wchar_t c:LowerPath(exe)) {h^=uint32_t(c);h*=1099511628211ull;}
  wchar_t buf[18]={};
  swprintf(buf,18,L"%016llx",static_cast<unsigned long long>(h));
  return buf;
}
bool IsValidPng(const fs::path& file) {
  const std::array<unsigned char,8> png{{137,80,78,71,13,10,26,10}};
  std::ifstream stream(file,std::ios::binary);
  std::array<unsigned char,8> signature{};
  return bool(stream.read(reinterpret_cast<char*>(signature.data()),8)) &&
         signature==png;
}
fs::path MakeIcon(const fs::path& executable) {
  const auto root=DataDir();
  if(root.empty()) return {};
  std::error_code ec;
  const auto icon_dir=root/L"icons";
  fs::create_directories(icon_dir,ec);
  if(ec) return {};
  const auto file=icon_dir/(IconHash(executable)+L".png");
  const bool cached=IsValidPng(file);
  if(cached) {
    const auto executable_time=fs::last_write_time(executable,ec);
    if(!ec) {
      const auto cached_time=fs::last_write_time(file,ec);
      if(!ec && cached_time>=executable_time) return file;
    }
  }
  HICON icon=nullptr;
  SHFILEINFOW info{};
  if(SHGetFileInfoW(executable.c_str(),0,&info,sizeof(info),SHGFI_ICON|SHGFI_LARGEICON))
    icon=info.hIcon;
  if(!icon) return cached?file:fs::path{};
  Gdiplus::GdiplusStartupInput input;
  ULONG_PTR token=0;
  if(Gdiplus::GdiplusStartup(&token,&input,nullptr)!=Gdiplus::Ok) {
    DestroyIcon(icon);return cached?file:fs::path{};
  }
  bool saved=false;
  auto temp=file;
  temp+=L".tmp."+std::to_wstring(GetCurrentProcessId());
  {
    Gdiplus::Bitmap bitmap(icon);
    const CLSID png={0x557cf406,0x1a04,0x11d3,
      {0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};
    saved=bitmap.GetLastStatus()==Gdiplus::Ok &&
          bitmap.Save(temp.c_str(),&png,nullptr)==Gdiplus::Ok &&
          IsValidPng(temp) &&
          MoveFileExW(temp.c_str(),file.c_str(),
                      MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
  }
  Gdiplus::GdiplusShutdown(token);
  DestroyIcon(icon);
  if(!saved) fs::remove(temp,ec);
  return saved||cached?file:fs::path{};
}
std::vector<std::string> Fields(const std::string& line) {
  std::vector<std::string> result;
  size_t begin=0;
  while(begin<=line.size()) {
    const size_t pos=line.find('\t',begin);
    result.push_back(Decode(line.substr(begin,pos==std::string::npos?pos:pos-begin)));
    if(pos==std::string::npos) break;
    begin=pos+1;
  }
  return result;
}
}
bool GameLibrary::Load(std::string* error) {
  const auto root=DataDir();
  if(root.empty()) return Fail(error,"No se encontro LOCALAPPDATA.");
  const auto stored=root/L"games.txt";
  std::error_code ec;
  const bool exists=fs::exists(stored,ec);
  if(ec) return Fail(error,"No se pudo consultar la biblioteca guardada.");
  if(!exists) {games_.clear();if(error)error->clear();return true;}
  if(!fs::is_regular_file(stored,ec) || ec ||
     fs::file_size(stored,ec)>16u*1024u*1024u || ec)
    return Fail(error,"El archivo de biblioteca no es valido o es demasiado grande.");
  std::ifstream in(stored,std::ios::binary);
  if(!in) return Fail(error,"No se pudo abrir la biblioteca guardada.");
  std::vector<SavedGame> loaded;
  std::string line;
  while(std::getline(in,line)) {
    if(loaded.size()>=512 || line.size()>65536)
      return Fail(error,"La biblioteca contiene demasiados datos.");
    if(!line.empty()&&line.back()=='\r') line.pop_back();
    const auto parts=Fields(line);
    if(parts.size()!=4 || (parts[2]!="0"&&parts[2]!="1"))
      return Fail(error,"La biblioteca contiene una entrada invalida.");
    try {
      SavedGame game;
      game.executable=fs::u8path(parts[0]);
      game.name=parts[1];
      game.optimized=parts[2]=="1";
      game.manual_config_folder=fs::u8path(parts[3]);
      if(!game.executable.is_absolute())
        return Fail(error,"La biblioteca contiene una ruta de ejecutable relativa.");
      auto found=std::find_if(loaded.begin(),loaded.end(),[&](const SavedGame& other){
        return LowerPath(other.executable)==LowerPath(game.executable);
      });
      if(found!=loaded.end())
        return Fail(error,"La biblioteca contiene juegos duplicados.");
      std::error_code icon_ec;
      if(fs::is_regular_file(game.executable,icon_ec))
        game.icon_png=MakeIcon(game.executable);
      loaded.push_back(std::move(game));
    } catch(...) {return Fail(error,"No se pudo leer una ruta guardada.");}
  }
  if(in.bad()) return Fail(error,"Error al leer la biblioteca guardada.");
  games_.swap(loaded);
  if(error) error->clear();
  return true;
}
bool GameLibrary::AddOrUpdate(const fs::path& executable,bool optimized,
                              std::string* error,const fs::path& manual_config_folder) {
  std::error_code ec;
  const auto absolute=fs::absolute(executable,ec);
  if(ec || absolute.empty())
    return Fail(error,"No se pudo resolver la ruta del ejecutable.");
  const auto normalized=absolute.lexically_normal();
  if(!fs::is_regular_file(normalized,ec))
    return Fail(error,"No existe el ejecutable del juego.");
  const auto name=normalized.filename().wstring();
  if(name.size()<4 || _wcsicmp(name.c_str()+name.size()-4,L".exe")!=0)
    return Fail(error,"La biblioteca solo admite ejecutables EXE.");
  const auto root=DataDir();
  if(root.empty()) return Fail(error,"No se encontro LOCALAPPDATA.");
  fs::create_directories(root,ec);
  if(ec) return Fail(error,"No se pudo crear el directorio de biblioteca.");
  auto old=games_;
  auto found=std::find_if(games_.begin(),games_.end(),[&](const SavedGame& game){
    return LowerPath(game.executable)==LowerPath(normalized);
  });
  fs::path config_folder;
  if(!manual_config_folder.empty()) {
    config_folder=fs::absolute(manual_config_folder,ec);
    if(ec) return Fail(error,"No se pudo resolver la carpeta INI.");
    config_folder=config_folder.lexically_normal();
  }
  if(found==games_.end()) {
    SavedGame game;
    game.executable=normalized;
    game.name=game.executable.stem().u8string();
    game.optimized=optimized;
    game.manual_config_folder=config_folder;
    game.icon_png=MakeIcon(game.executable);
    games_.push_back(std::move(game));
  } else {
    found->optimized=found->optimized||optimized;
    if(!config_folder.empty()) found->manual_config_folder=config_folder;
  }
  const auto temp=root/L"games.txt.tmp";
  {
    std::ofstream file(temp,std::ios::binary|std::ios::trunc);
    if(!file) {games_=std::move(old);return Fail(error,"No se pudo escribir la biblioteca.");}
    for(const auto& game:games_) {
      file<<Encode(game.executable.u8string())<<'\t'
          <<Encode(game.name)<<'\t'
          <<(game.optimized?"1":"0")<<'\t'
          <<Encode(game.manual_config_folder.u8string())<<'\n';
    }
    file.flush();
    if(!file) {games_=std::move(old);return Fail(error,"Error al escribir la biblioteca.");}
  }
  if(!MoveFileExW(temp.c_str(),(root/L"games.txt").c_str(),
                  MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)) {
    fs::remove(temp,ec);
    games_=std::move(old);
    return Fail(error,"No se pudo actualizar la biblioteca.");
  }
  if(error)error->clear();
  return true;
}
}
