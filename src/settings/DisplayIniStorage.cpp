#include "DisplayIniStorage.h"
#include "DisplaySettings.h"
#include "DisplayIniDocument.h"
#include <chrono>
#include <fstream>
#include <iterator>
#include <system_error>
#ifdef _WIN32
#include <windows.h>
#endif

namespace ueopt {
namespace fs=std::filesystem;
namespace display_storage {
using display_ini::Lower;
constexpr size_t kMaxSize = 4*1024*1024;
bool Fail(std::string* error,const std::string& message) {
  if(error) *error=message;
  return false;
}
void Clear(std::string* error) {if(error) error->clear();}
bool ReadBytes(const fs::path& file,std::string& bytes,std::string* error) {
  std::error_code ec;
  const auto size=fs::file_size(file,ec);
  if(ec || size>kMaxSize) return Fail(error,"INI inexistente o mayor que 4 MB.");
  std::ifstream stream(file,std::ios::binary);
  if(!stream) return Fail(error,"No se pudo abrir GameUserSettings.ini.");
  bytes.assign(std::istreambuf_iterator<char>(stream),std::istreambuf_iterator<char>());
  if(stream.bad()) return Fail(error,"Error leyendo GameUserSettings.ini.");
  if(bytes.find('\0')!=std::string::npos ||
     (bytes.size()>=2 && ((unsigned char)bytes[0]==0xff && (unsigned char)bytes[1]==0xfe ||
                           (unsigned char)bytes[0]==0xfe && (unsigned char)bytes[1]==0xff)))
    return Fail(error,"INI UTF-16 o binario: no se cambiara su codificacion.");
  Clear(error);
  return true;
}
static bool WriteAtomic(const fs::path& file,const std::string& data,std::string* error) {
  if(data.size()>kMaxSize) return Fail(error,"INI resultante demasiado grande.");
  std::error_code ec;
  const auto dir=file.parent_path();
  if(!fs::is_directory(dir,ec)) return Fail(error,"No existe la carpeta Saved/Config del juego.");
  fs::path temp;
  const auto seed=std::chrono::steady_clock::now().time_since_epoch().count();
  for(unsigned i=0;i<100;i++) {
    temp=file;
    temp+=L".ueoptimizer-"+std::to_wstring(seed)+L"-"+std::to_wstring(i)+L".tmp";
    if(!fs::exists(temp,ec)) break;
  }
  if(fs::exists(temp,ec)) return Fail(error,"No se pudo reservar archivo temporal.");
  {
    std::ofstream out(temp,std::ios::binary | std::ios::trunc);
    if(!out) return Fail(error,"No se pudo crear archivo temporal.");
    out.write(data.data(),static_cast<std::streamsize>(data.size()));
    out.flush();
    if(!out.good()) {
      out.close();
      fs::remove(temp,ec);
      return Fail(error,"Error al escribir el archivo temporal.");
    }
  }
#ifdef _WIN32
  const bool moved=MoveFileExW(temp.c_str(),file.c_str(),
                   MOVEFILE_WRITE_THROUGH | MOVEFILE_REPLACE_EXISTING)!=0;
#else
  fs::rename(temp,file,ec);
  const bool moved=!ec;
#endif
  if(!moved) {
    fs::remove(temp,ec);
    return Fail(error,"No se pudo guardar. Comprueba permisos y cierra el juego.");
  }
  Clear(error);
  return true;
}
static fs::path BackupPath(const fs::path& ini) {
  auto backup=ini;
  backup+=L".ueoptimizer.bak";
  return backup;
}
static fs::path AbsentPath(const fs::path& ini) {
  auto marker=ini;
  marker+=L".ueoptimizer.absent";
  return marker;
}
static bool PreserveBeforeRestore(const fs::path& ini,std::string* error) {
  std::error_code ec;
  if(!fs::is_regular_file(ini,ec)) return true;
  const auto seed=std::chrono::steady_clock::now().time_since_epoch().count();
  for(unsigned i=0;i<100;i++) {
    auto copy=ini;
    copy+=L".ueoptimizer.before-restore-"+std::to_wstring(seed)+L"-"+
          std::to_wstring(i)+L".bak";
    ec.clear();
    if(fs::exists(copy,ec)) continue;
    fs::copy_file(ini,copy,fs::copy_options::none,ec);
    if(!ec) return true;
    return Fail(error,"No se pudo proteger el estado actual: "+ec.message());
  }
  return Fail(error,"No se pudo reservar un nombre para el respaldo de restauracion.");
}
bool ValidDestination(const fs::path& ini,std::string* error) {
  if(Lower(ini.filename().string())!="gameusersettings.ini")
    return Fail(error,"El destino debe llamarse GameUserSettings.ini.");
  std::error_code ec;
  if(!fs::is_directory(ini.parent_path(),ec))
    return Fail(error,"No existe la carpeta de configuracion del juego.");
  if(fs::is_symlink(ini,ec))
    return Fail(error,"No se permite modificar enlaces simbolicos.");
  return true;
}
bool SaveEditedIni(const fs::path& ini,const std::string& original,
                   const std::string& edited,bool exists,std::string* error) {
  if(original==edited) {Clear(error);return true;}
  std::error_code ec;
  const auto backup=BackupPath(ini),marker=AbsentPath(ini);
  if(fs::exists(backup,ec) && fs::exists(marker,ec))
    return Fail(error,"Existe un respaldo contradictorio.");
  if(!exists && (fs::exists(backup,ec)||fs::exists(marker,ec)))
    return Fail(error,"El archivo original falta. Restaura antes de continuar.");
  bool new_backup=false;
  if(!fs::exists(backup,ec)&&!fs::exists(marker,ec)) {
    if(exists) {
      fs::copy_file(ini,backup,fs::copy_options::none,ec);
      if(ec) return Fail(error,"No se pudo guardar el respaldo original: "+ec.message());
    } else if(!WriteAtomic(marker,"UEOptimizer GameUserSettings.ini originally absent\n",error))
      return false;
    new_backup=true;
  }
  if(!WriteAtomic(ini,edited,error)) {
    if(new_backup) {
      std::error_code ignored;
      fs::remove(exists?backup:marker,ignored);
    }
    return false;
  }
  Clear(error);return true;
}
} // namespace display_storage

bool RestoreDisplaySettings(const fs::path& ini,std::string* error) {
  using namespace display_storage;
  if(!ValidDestination(ini,error)) return false;
  std::error_code ec;
  const auto backup=BackupPath(ini),marker=AbsentPath(ini);
  if(fs::is_regular_file(backup,ec)) {
    std::string original;
    if(!ReadBytes(backup,original,error)) return false;
    if(!PreserveBeforeRestore(ini,error)) return false;
    return WriteAtomic(ini,original,error);
  }
  if(fs::is_regular_file(marker,ec)) {
    std::string expected;
    if(!ReadBytes(marker,expected,error)) return false;
    if(expected!="UEOptimizer GameUserSettings.ini originally absent\n")
      return Fail(error,"Marcador de ausencia invalido.");
    if(!PreserveBeforeRestore(ini,error)) return false;
    if(fs::exists(ini,ec) && !fs::remove(ini,ec))
      return Fail(error,"No se pudo eliminar el INI que se creo.");
    ec.clear();
    if(!fs::remove(marker,ec) || ec)
      return Fail(error,"Se restauro el archivo pero no se pudo quitar el marcador: "+ec.message());
    Clear(error);return true;
  }
  return Fail(error,"No existe un respaldo de pantalla creado por UEOptimizer.");
}
} // namespace ueopt
