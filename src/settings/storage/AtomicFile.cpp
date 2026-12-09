#include "settings/EngineIniStorage.h"
#include "settings/IniDocument.h"
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iterator>
#include <system_error>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <cerrno>
#include <fcntl.h>
#include <unistd.h>
#endif

namespace ueopt {
namespace fs = std::filesystem;
namespace settings_file {
using ini::Lower;
bool Fail(std::string* error, const std::string& why) {
  if (error) *error = why;
  return false;
}
void Success(std::string* error) { if (error) error->clear(); }
bool IsNamed(const fs::path& path, const char* name) {
  return Lower(path.filename().string()) == Lower(name);
}
bool Inspect(const fs::path& path, bool& exists, std::string* error) {
  if (path.empty()) return Fail(error, "Ruta vacia.");
  std::error_code ec;
  const auto status = fs::symlink_status(path, ec);
  if (ec == std::errc::no_such_file_or_directory) ec.clear();
  if (ec) return Fail(error, "No se pudo examinar el archivo: " + ec.message());
  exists = fs::exists(status);
  if (exists && !fs::is_regular_file(status))
    return Fail(error, "La ruta debe ser un archivo normal, sin enlaces simbolicos.");
  return true;
}
bool ReadFile(const fs::path& path, std::uintmax_t limit, std::string& bytes,
              std::string* error) {
  bool exists = false;
  if (!Inspect(path, exists, error)) return false;
  if (!exists) return Fail(error, "Archivo inexistente.");
  std::error_code ec;
  const auto size = fs::file_size(path, ec);
  if (ec) return Fail(error, "No se pudo medir el archivo: " + ec.message());
  if (size > limit) return Fail(error, "Archivo demasiado grande.");
  std::ifstream input(path, std::ios::binary);
  if (!input) return Fail(error, "No se pudo abrir el archivo para lectura.");
  std::string data((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
  if (input.bad()) return Fail(error, "Error leyendo el archivo.");
  bytes = std::move(data);
  return true;
}
bool ValidEncoding(const std::string& bytes, std::string* error) {
  if (bytes.size() >= 2 &&
      ((static_cast<unsigned char>(bytes[0]) == 0xff &&
        static_cast<unsigned char>(bytes[1]) == 0xfe) ||
       (static_cast<unsigned char>(bytes[0]) == 0xfe &&
        static_cast<unsigned char>(bytes[1]) == 0xff)))
    return Fail(error, "Engine.ini usa UTF-16; no se modifico.");
  if (bytes.find('\0') != std::string::npos)
    return Fail(error, "Engine.ini contiene bytes nulos o una codificacion incompatible.");
  return true;
}
bool EnsureFolder(const fs::path& path, std::string* error) {
  const auto folder = path.has_parent_path() ? path.parent_path() : fs::path(".");
  std::error_code ec;
  if (!fs::is_directory(folder, ec))
    return Fail(error, "La carpeta de destino no existe o no es accesible.");
  return true;
}
// El temporal se escribe en el mismo volumen, se descarga a disco y se
// reemplaza de una sola operacion. Un error deja intacto el destino.
bool WriteAtomic(const fs::path& destination, const std::string& bytes,
                 std::string* error) {
  if (!EnsureFolder(destination, error)) return false;
  bool exists = false;
  if (!Inspect(destination, exists, error)) return false;
  fs::path temp;
  const auto nonce = std::chrono::steady_clock::now().time_since_epoch().count();
  bool created = false;
  for (int attempt = 0; attempt < 64; ++attempt) {
    temp = destination;
    temp += ".ueopt-tmp-" + std::to_string(nonce) + "-" + std::to_string(attempt);
#ifdef _WIN32
    HANDLE handle = CreateFileW(temp.c_str(), GENERIC_WRITE, 0, nullptr,
                                CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (handle == INVALID_HANDLE_VALUE) {
      const DWORD code = GetLastError();
      if (code == ERROR_FILE_EXISTS || code == ERROR_ALREADY_EXISTS) continue;
      return Fail(error, "No se pudo crear el archivo temporal.");
    }
    created = true;
    size_t pos = 0;
    while (created && pos < bytes.size()) {
      const auto remaining = std::min<size_t>(bytes.size() - pos, 1024 * 1024);
      const DWORD count = static_cast<DWORD>(remaining);
      DWORD written = 0;
      created = WriteFile(handle, bytes.data() + pos, count, &written, nullptr) != FALSE &&
                written == count;
      pos += written;
    }
    if (created) created = FlushFileBuffers(handle) != FALSE;
    if (!CloseHandle(handle)) created = false;
#else
    const int fd = open(temp.c_str(), O_WRONLY | O_CREAT | O_EXCL, 0666);
    if (fd < 0) {
      if (errno == EEXIST) continue;
      return Fail(error, "No se pudo crear el archivo temporal.");
    }
    created = true;
    size_t pos = 0;
    while (created && pos < bytes.size()) {
      const auto count = write(fd, bytes.data() + pos, bytes.size() - pos);
      if (count < 0 && errno == EINTR) continue;
      if (count <= 0) { created = false; break; }
      pos += static_cast<size_t>(count);
    }
    if (created) created = fsync(fd) == 0;
    if (close(fd) != 0) created = false;
#endif
    if (!created) {
      std::error_code ignored;
      fs::remove(temp, ignored);
      return Fail(error, "Error al escribir el archivo temporal.");
    }
    break;
  }
  if (!created) return Fail(error, "No hay un nombre temporal disponible.");
#ifndef _WIN32
  if (exists) {
    std::error_code ec;
    const auto perms = fs::status(destination, ec).permissions();
    if (!ec) fs::permissions(temp, perms, ec);
    if (ec) {
      std::error_code ignored;
      fs::remove(temp, ignored);
      return Fail(error, "No se conservaron los permisos del archivo.");
    }
  }
#endif
#ifdef _WIN32
  if (!MoveFileExW(temp.c_str(), destination.c_str(),
                   MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
    std::error_code ignored;
    fs::remove(temp, ignored);
    return Fail(error, "No se pudo reemplazar el archivo de forma atomica.");
  }
#else
  std::error_code ec;
  fs::rename(temp, destination, ec);
  if (ec) {
    std::error_code ignored;
    fs::remove(temp, ignored);
    return Fail(error, "No se pudo reemplazar el archivo: " + ec.message());
  }
#endif
  return true;
}
} // namespace settings_file
} // namespace ueopt
