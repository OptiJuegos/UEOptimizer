#include "settings/EngineIniStorage.h"
#include "settings/OptimizerSettings.h"
#include <system_error>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace ueopt {
namespace fs = std::filesystem;
namespace settings_file {
constexpr char kAbsentMarker[] = "UEOPTIMIZER_CREATED_ENGINE_INI_V1\n";
fs::path MarkerPath(const fs::path& path) {
  auto marker = path;
  marker += ".ueoptimizer.absent";
  return marker;
}
fs::path AttributesMarkerPath(const fs::path& path) {
  auto marker=path;
  marker+=".ueoptimizer.attributes";
  return marker;
}
#ifdef _WIN32
bool GetReadOnly(const fs::path& path,bool& exists,bool& readonly,std::string* error) {
  const DWORD attributes=GetFileAttributesW(path.c_str());
  if(attributes==INVALID_FILE_ATTRIBUTES) {
    if(GetLastError()==ERROR_FILE_NOT_FOUND || GetLastError()==ERROR_PATH_NOT_FOUND) {
      exists=false;readonly=false;return true;
    }
    return Fail(error,"No se pudieron leer los atributos del archivo.");
  }
  if((attributes&FILE_ATTRIBUTE_DIRECTORY)!=0 || (attributes&FILE_ATTRIBUTE_REPARSE_POINT)!=0)
    return Fail(error,"No se modifican directorios ni enlaces de Engine.ini.");
  exists=true;
  readonly=(attributes&FILE_ATTRIBUTE_READONLY)!=0;
  return true;
}
bool SetReadOnly(const fs::path& path,bool readonly,std::string* error) {
  DWORD attributes=GetFileAttributesW(path.c_str());
  if(attributes==INVALID_FILE_ATTRIBUTES)
    return Fail(error,"No se pudieron leer atributos de Engine.ini.");
  if(readonly) attributes|=FILE_ATTRIBUTE_READONLY;
  else attributes&=~FILE_ATTRIBUTE_READONLY;
  if(attributes==0) attributes=FILE_ATTRIBUTE_NORMAL;
  if(!SetFileAttributesW(path.c_str(),attributes))
    return Fail(error,"No se pudo modificar el atributo solo lectura de Engine.ini.");
  return true;
}
#else
bool GetReadOnly(const fs::path& path,bool& exists,bool& readonly,std::string* error) {
  std::error_code ec;exists=fs::exists(path,ec);
  if(ec) return Fail(error,ec.message());
  readonly=exists && (fs::status(path,ec).permissions()&fs::perms::owner_write)==fs::perms::none;
  return !ec || Fail(error,ec.message());
}
bool SetReadOnly(const fs::path& path,bool readonly,std::string* error) {
  std::error_code ec;
  fs::permissions(path,fs::perms::owner_write,
    readonly?fs::perm_options::remove:fs::perm_options::add,ec);
  return !ec || Fail(error,ec.message());
}
#endif
bool ValidEnginePath(const fs::path& path, std::string* error) {
  if (!IsNamed(path, "Engine.ini"))
    return Fail(error, "Selecciona una ruta llamada Engine.ini.");
  return EnsureFolder(path, error);
}
bool WriteWithEngineBackup(const fs::path& ini,const std::string& original,
                           const std::string& edited,bool present,std::string* error) {
  const auto backup=BackupPath(ini),marker=MarkerPath(ini);
  const auto attr_marker=AttributesMarkerPath(ini);
  bool exists_now=false,was_readonly=false;
  if(!GetReadOnly(ini,exists_now,was_readonly,error)) return false;
  if(present!=exists_now) return Fail(error,"Engine.ini cambio mientras se guardaba.");
  bool backed_up=false,marked=false;
  if(!Inspect(backup,backed_up,error)||!Inspect(marker,marked,error)) return false;
  if(backed_up && marked) return Fail(error,"Existen dos backups incompatibles.");
  if(!present && (backed_up || marked))
    return Fail(error,"El Engine.ini original ya no existe; restaura primero.");
  bool recorded=false,created=false;
  bool known=false;
  if(!Inspect(attr_marker,known,error)) return false;
  if(!known) {
    if(!WriteAtomic(attr_marker,was_readonly?"readonly\\n":"writable\\n",error)) return false;
    recorded=true;
  }
  if(!backed_up && !marked) {
    if(!WriteAtomic(present?backup:marker,
                    present?original:std::string(kAbsentMarker),error)) {
      if(recorded){std::error_code ignored;fs::remove(attr_marker,ignored);}
      return false;
    }
    created=true;
  }
  if(present && was_readonly && !SetReadOnly(ini,false,error)) return false;
  if(original!=edited && !WriteAtomic(ini,edited,error)) {
    if(present && was_readonly) SetReadOnly(ini,true,nullptr);
    if(created) {
      std::error_code ec;
      fs::remove(present?backup:marker,ec);
    }
    if(recorded){std::error_code ignored;fs::remove(attr_marker,ignored);}
    return false;
  }
  if(!SetReadOnly(ini,true,error)) {
    // On failed protection do not announce success. Current edited data and
    // original backup remain available for a safe retry/restore.
    return false;
  }
  Success(error);return true;
}
} // namespace settings_file

fs::path BackupPath(const fs::path& path) {
  auto backup = path;
  backup += ".ueoptimizer.bak";
  return backup;
}
bool RestoreBackup(const fs::path& ini, std::string* error) {
  using namespace settings_file;
  if (!ValidEnginePath(ini, error)) return false;
  const auto backup = BackupPath(ini), marker = MarkerPath(ini);
  bool present = false, backed_up = false, marked = false;
  if (!Inspect(ini, present, error) || !Inspect(backup, backed_up, error) ||
      !Inspect(marker, marked, error)) return false;
  if (backed_up == marked)
    return Fail(error, "No hay un unico backup disponible para restaurar.");
  const auto attr_marker=AttributesMarkerPath(ini);
  bool tracked=false;
  if(!Inspect(attr_marker,tracked,error)) return false;
  bool original_readonly=false;
  if(tracked) {
    std::string attributes;
    if(!ReadFile(attr_marker,kMaxPreset,attributes,error)) return false;
    if(attributes!="readonly\\n" && attributes!="writable\\n")
      return Fail(error,"Marcador de atributos de Engine.ini invalido.");
    original_readonly=attributes=="readonly\\n";
  }
  bool exists_now=false,current_readonly=false;
  if(!GetReadOnly(ini,exists_now,current_readonly,error)) return false;
  if(exists_now && current_readonly && !SetReadOnly(ini,false,error)) return false;
  if (marked) {
    std::string content;
    if (!ReadFile(marker, kMaxPreset, content, error) || content != kAbsentMarker) {
      if(exists_now && current_readonly) SetReadOnly(ini,true,nullptr);
      return Fail(error, "Marcador de backup invalido.");
    }
    std::error_code ec;
    if (present) fs::remove(ini, ec);
    if (ec) return Fail(error, "No se pudo eliminar Engine.ini: " + ec.message());
  } else {
    std::string original;
    if (!ReadFile(backup, kMaxIni, original, error) ||
        !WriteAtomic(ini, original, error)) {
      if(exists_now && current_readonly) SetReadOnly(ini,true,nullptr);
      return false;
    }
    if(tracked && !SetReadOnly(ini,original_readonly,error)) return false;
  }
  std::error_code ec;
  fs::remove(marked ? marker : backup, ec);
  if (ec)
    return Fail(error, "Restaurado, pero no se pudo eliminar el backup: " + ec.message());
  if(tracked) {
    fs::remove(attr_marker,ec);
    if(ec) return Fail(error,"Restaurado, pero no se pudo eliminar el marcador de atributos.");
  }
  Success(error);
  return true;
}
} // namespace ueopt
