#include "common/FlatJson.h"
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <utility>

namespace ueopt {
namespace {
void AppendUtf8(std::string& out, unsigned codepoint) {
  if(codepoint <= 0x7f) out += char(codepoint);
  else if(codepoint <= 0x7ff) {
    out += char(0xc0 | (codepoint >> 6));
    out += char(0x80 | (codepoint & 0x3f));
  } else if(codepoint <= 0xffff) {
    out += char(0xe0 | (codepoint >> 12));
    out += char(0x80 | ((codepoint >> 6) & 0x3f));
    out += char(0x80 | (codepoint & 0x3f));
  } else {
    out += char(0xf0 | (codepoint >> 18));
    out += char(0x80 | ((codepoint >> 12) & 0x3f));
    out += char(0x80 | ((codepoint >> 6) & 0x3f));
    out += char(0x80 | (codepoint & 0x3f));
  }
}

class FlatJsonReader {
public:
  explicit FlatJsonReader(const std::string& bytes) : bytes_(bytes) {}

  std::unordered_map<std::string, std::string> Parse() {
    if(bytes_.compare(0, 3, "\xef\xbb\xbf") == 0) position_ = 3;
    Spaces();
    Expect('{');
    Spaces();
    std::unordered_map<std::string, std::string> result;
    if(Take('}')) { Spaces(); End(); return result; }
    for(;;) {
      const std::string key = ReadString();
      Spaces();
      Expect(':');
      Spaces();
      const std::string value = ReadString();
      if(!result.emplace(key, value).second)
        throw std::runtime_error("Clave JSON duplicada: " + key);
      Spaces();
      if(Take('}')) break;
      Expect(',');
      Spaces();
    }
    Spaces();
    End();
    return result;
  }

private:
  const std::string& bytes_;
  size_t position_ = 0;

  void Spaces() {
    while(position_ < bytes_.size() &&
          (bytes_[position_] == ' ' || bytes_[position_] == '\r' ||
           bytes_[position_] == '\n' || bytes_[position_] == '\t')) ++position_;
  }
  bool Take(char ch) {
    if(position_ < bytes_.size() && bytes_[position_] == ch) {
      ++position_; return true;
    }
    return false;
  }
  void Expect(char ch) {
    if(!Take(ch)) throw std::runtime_error("Sintaxis JSON invalida en byte " + std::to_string(position_));
  }
  void End() {
    if(position_ != bytes_.size()) throw std::runtime_error("Datos adicionales despues del objeto JSON");
  }
  unsigned Hex4() {
    if(position_ + 4 > bytes_.size()) throw std::runtime_error("Escape Unicode incompleto");
    unsigned value = 0;
    for(int i = 0; i < 4; ++i) {
      const unsigned char ch = (unsigned char)bytes_[position_++];
      value <<= 4;
      if(ch >= '0' && ch <= '9') value += ch - '0';
      else if(ch >= 'a' && ch <= 'f') value += ch - 'a' + 10;
      else if(ch >= 'A' && ch <= 'F') value += ch - 'A' + 10;
      else throw std::runtime_error("Digito Unicode invalido");
    }
    return value;
  }
  std::string ReadString() {
    Expect('"');
    std::string out;
    while(position_ < bytes_.size()) {
      const unsigned char ch = (unsigned char)bytes_[position_++];
      if(ch == '"') return out;
      if(ch < 0x20) throw std::runtime_error("Caracter de control en cadena JSON");
      if(ch != '\\') { out += char(ch); continue; }
      if(position_ >= bytes_.size()) break;
      switch(const char escaped = bytes_[position_++]) {
        case '"': out += '"'; break;
        case '\\': out += '\\'; break;
        case '/': out += '/'; break;
        case 'b': out += '\b'; break;
        case 'f': out += '\f'; break;
        case 'n': out += '\n'; break;
        case 'r': out += '\r'; break;
        case 't': out += '\t'; break;
        case 'u': {
          unsigned value = Hex4();
          if(value >= 0xd800 && value <= 0xdbff) {
            Expect('\\'); Expect('u');
            const unsigned low = Hex4();
            if(low < 0xdc00 || low > 0xdfff)
              throw std::runtime_error("Par sustituto Unicode invalido");
            value = 0x10000 + ((value - 0xd800) << 10) + (low - 0xdc00);
          } else if(value >= 0xdc00 && value <= 0xdfff)
            throw std::runtime_error("Sustituto Unicode sin pareja");
          AppendUtf8(out, value);
          break;
        }
        default: throw std::runtime_error("Escape JSON invalido");
      }
    }
    throw std::runtime_error("Cadena JSON sin terminar");
  }
};


} // namespace

bool LoadFlatJson(const std::filesystem::path& file,
                  std::unordered_map<std::string,std::string>& entries,
                  std::string* error) {
  if(error) error->clear();
  try {
    std::ifstream stream(file,std::ios::binary);
    if(!stream) throw std::runtime_error("No se pudo abrir " + file.u8string());
    std::string bytes((std::istreambuf_iterator<char>(stream)),{});
    if(stream.bad())throw std::runtime_error("No se pudo leer "+file.u8string());
    return LoadFlatJsonContent(bytes,entries,error);
  } catch(const std::exception& e) {
    if(error) *error=e.what();
    return false;
  }
}
bool LoadFlatJsonContent(const std::string& bytes,
                         std::unordered_map<std::string,std::string>& entries,
                         std::string* error) {
  if(error)error->clear();
  try {
    if(bytes.size()>2*1024*1024)
      throw std::runtime_error("El catalogo JSON supera 2 MiB");
    auto next=FlatJsonReader(bytes).Parse();
    entries=std::move(next);
    return true;
  } catch(const std::exception& e) {
    if(error)*error=e.what();
    return false;
  }
}
} // namespace ueopt
