#include "TextCatalog.h"
#include "common/FlatJson.h"
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <utility>
#include <vector>

namespace ueopt {
namespace {

std::string EscapeRml(const std::string& value) {
  std::string out;
  out.reserve(value.size());
  for(const char ch : value) {
    switch(ch) {
      case '&': out += "&amp;"; break;
      case '<': out += "&lt;"; break;
      case '>': out += "&gt;"; break;
      case '\'': out += "&#39;"; break;
      case '"': out += "&quot;"; break;
      default: out += ch;
    }
  }
  return out;
}

} // namespace

bool TextCatalog::Load(const std::filesystem::path& file, std::string* error) {
  std::unordered_map<std::string,std::string> next;
  if(!LoadFlatJson(file,next,error)) return false;
  entries_ = std::move(next);
  return true;
}
bool TextCatalog::LoadContent(const std::string& json,std::string* error) {
  std::unordered_map<std::string,std::string> next;
  if(!LoadFlatJsonContent(json,next,error))return false;
  entries_=std::move(next);
  return true;
}

std::string TextCatalog::Get(const std::string& key, const std::string& fallback) const {
  const auto found = entries_.find(key);
  return found == entries_.end() ? fallback : found->second;
}

std::string TextCatalog::Format(const std::string& key,
                                std::initializer_list<std::string> args) const {
  return Format(key, std::vector<std::string>(args));
}

std::string TextCatalog::Format(const std::string& key,
                                const std::vector<std::string>& values) const {
  const auto source=Get(key,"[missing:"+key+"]");
  std::string output;
  output.reserve(source.size());
  for(size_t i=0;i<source.size();) {
    if(source[i]=='{' && i+2<source.size() && source[i+1]>='0' &&
       source[i+1]<='9' && source[i+2]=='}') {
      const size_t index=size_t(source[i+1]-'0');
      if(index<values.size()) output+=values[index];
      else output.append(source,i,3); // Expose missing placeholders.
      i+=3;
    } else output+=source[i++];
  }
  return output;
}

bool TextCatalog::Contains(const std::string& key) const {
  return entries_.find(key) != entries_.end();
}

std::string TextCatalog::ExpandRml(const std::string& source) const {
  std::string out;
  out.reserve(source.size());
  size_t pos = 0;
  while(pos < source.size()) {
    const size_t open = source.find("{{", pos);
    if(open == std::string::npos) { out.append(source, pos); break; }
    out.append(source, pos, open - pos);
    const size_t close = source.find("}}", open + 2);
    if(close == std::string::npos) { out.append(source, open); break; }
    const std::string key = source.substr(open + 2, close - open - 2);
    const auto found = entries_.find(key);
    if(found != entries_.end()) out += EscapeRml(found->second);
    else out.append(source, open, close + 2 - open);
    pos = close + 2;
  }
  return out;
}

TextCatalog& Strings() {
  static TextCatalog catalog;
  return catalog;
}

std::string Text(const char* key) {
  return Strings().Get(key,"[missing:"+std::string(key)+"]");
}

std::string Textf(const char* key, std::initializer_list<std::string> args) {
  return Strings().Format(key,args);
}

std::string Tr(const char* key, const char* fallback) {
  return Strings().Get(key, fallback);
}

std::string TrRml(const std::string& key) {
  return EscapeRml(Strings().Get(key, "[missing:" + key + "]"));
}

} // namespace ueopt
