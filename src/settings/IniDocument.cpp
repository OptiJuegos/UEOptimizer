#include "IniDocument.h"
#include <algorithm>
#include <cctype>
#include <charconv>

namespace ueopt::ini {
bool ParseInt(const std::string& text, int& value) {
  if (text.empty()) return false;
  auto result = std::from_chars(text.data(), text.data() + text.size(), value);
  return result.ec == std::errc() && result.ptr == text.data() + text.size();
}
std::string Lower(std::string text) {
  std::transform(text.begin(), text.end(), text.begin(),
                 [](unsigned char c) { return char(std::tolower(c)); });
  return text;
}
std::string Trim(const std::string& text) {
  const auto first = text.find_first_not_of(" \r\t\n");
  if (first == std::string::npos) return {};
  return text.substr(first, text.find_last_not_of(" \r\t\n") - first + 1);
}
std::vector<Line> Split(const std::string& bytes) {
  std::vector<Line> lines;
  for (size_t start = 0; start < bytes.size();) {
    const auto end = bytes.find('\n', start);
    if (end == std::string::npos) {
      lines.push_back({bytes.substr(start), ""});
      break;
    }
    const bool crlf = end > start && bytes[end - 1] == '\r';
    lines.push_back({bytes.substr(start, end - start - (crlf ? 1 : 0)),
                     crlf ? "\r\n" : "\n"});
    start = end + 1;
  }
  return lines;
}
std::string Join(const std::vector<Line>& lines) {
  std::string result;
  for (const auto& line : lines) result += line.text + line.ending;
  return result;
}
std::string Section(const std::string& line) {
  auto body = Trim(line);
  if (body.size() >= 3 && static_cast<unsigned char>(body[0]) == 0xef &&
      static_cast<unsigned char>(body[1]) == 0xbb &&
      static_cast<unsigned char>(body[2]) == 0xbf) body.erase(0, 3);
  if (body.empty() || body.front() != '[') return {};
  const auto closing = body.find(']');
  if (closing == std::string::npos) return {};
  const auto suffix = Trim(body.substr(closing + 1));
  if (!suffix.empty() && suffix.front() != ';' && suffix.front() != '#') return {};
  return Lower(Trim(body.substr(1, closing - 1)));
}
std::string Key(const std::string& line) {
  const auto body = Trim(line);
  if (body.empty() || body[0] == ';' || body[0] == '#' || body[0] == '[') return {};
  const auto equals = body.find('=');
  return equals == std::string::npos ? "" : Lower(Trim(body.substr(0, equals)));
}
std::string Value(const std::string& line) {
  const auto equals = line.find('=');
  if (equals == std::string::npos) return {};
  auto tail = line.substr(equals + 1);
  const auto comment = tail.find_first_of(";#");
  if (comment != std::string::npos) tail.erase(comment);
  return Trim(tail);
}
std::string ReplaceValue(const std::string& line, const std::string& value) {
  const auto equals = line.find('=');
  if (equals == std::string::npos) return line;
  const auto tail = line.substr(equals + 1);
  const auto first = tail.find_first_not_of(" \t");
  if (first == std::string::npos) return line + value;
  const auto comment = tail.find_first_of(";#", first);
  size_t suffix = tail.size();
  if (comment != std::string::npos) suffix = comment;
  while (suffix > first && (tail[suffix - 1] == ' ' || tail[suffix - 1] == '\t'))
    --suffix;
  return line.substr(0, equals + 1) + tail.substr(0, first) + value + tail.substr(suffix);
}
// Update only selected keys in a named section. Preserve all other
// sections, comments, line endings and duplicate occurrences.
std::string UpdateSelectedKeys(const std::string& original,
                               const std::string& section_name,
                               const std::vector<CVar>& desired) {
  if(desired.empty()) return original;
  auto lines=Split(original);
  const std::string ending=original.find("\r\n")==std::string::npos?"\n":"\r\n";
  std::vector<bool> found(desired.size(),false);
  bool inside=false,has_section=false;
  size_t insertion=lines.size();
  for(size_t i=0;i<lines.size();++i) {
    const auto section=Section(lines[i].text);
    if(!section.empty()) {
      if(inside) {insertion=i;inside=false;}
      // Unreal INIs may repeat the same section. An override in a later
      // occurrence must not silently undo an earlier updated value.
      if(section==Lower(section_name)) {
        has_section=true;inside=true;insertion=i+1;
      }
      continue;
    }
    if(!inside) continue;
    insertion=i+1;
    const auto key=Key(lines[i].text);
    for(size_t j=0;j<desired.size();++j) if(key==Lower(desired[j].name)) {
      found[j]=true;
      if(Value(lines[i].text)!=desired[j].value)
        lines[i].text=ReplaceValue(lines[i].text,desired[j].value);
      break;
    }
  }
  if(!has_section) {
    if(!lines.empty() && lines.back().ending.empty()) lines.back().ending=ending;
    if(!lines.empty() && !lines.back().text.empty()) lines.push_back({"",ending});
    lines.push_back({"["+section_name+"]",ending});
    insertion=lines.size();
  } else if(insertion==lines.size() && !lines.empty() && lines.back().ending.empty()) {
    if(std::find(found.begin(),found.end(),false)!=found.end())
      lines.back().ending=ending;
  }
  std::vector<Line> additions;
  for(size_t j=0;j<desired.size();++j)
    if(!found[j]) additions.push_back({std::string(desired[j].name)+"="+desired[j].value,ending});
  lines.insert(lines.begin()+static_cast<std::ptrdiff_t>(insertion),additions.begin(),additions.end());
  return Join(lines);
}
std::string UpdateExistingKeys(const std::string& original,
                               const std::string& section_name,
                               const std::vector<CVar>& desired) {
  if(desired.empty()) return original;
  auto lines=Split(original);
  bool inside=false;
  const auto wanted=Lower(section_name);
  for(auto& line:lines) {
    const auto heading=Section(line.text);
    if(!heading.empty()) {inside=heading==wanted;continue;}
    if(!inside) continue;
    const auto key=Key(line.text);
    for(const auto& option:desired) {
      if(key!=Lower(option.name)) continue;
      if(Value(line.text)!=option.value)
        line.text=ReplaceValue(line.text,option.value);
      break;
    }
  }
  return Join(lines);
}
} // namespace ueopt::ini
