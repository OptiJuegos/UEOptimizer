#include "UE3IniDocument.h"
#include <algorithm>
#include <charconv>
#include <cctype>
#include <cmath>
#include <iomanip>
#include <locale>
#include <sstream>

namespace ueopt::ue3_ini {
std::string Lower(std::string s) {
  std::transform(s.begin(),s.end(),s.begin(),[](unsigned char c){return char(std::tolower(c));});
  return s;
}
std::string Trim(const std::string& s) {
  const auto a=s.find_first_not_of(" \r\n\t");
  return a==std::string::npos?"":s.substr(a,s.find_last_not_of(" \r\n\t")-a+1);
}
std::vector<Line> Split(const std::string& text) {
  std::vector<Line> result;
  for(size_t a=0;a<text.size();) {
    const auto b=text.find('\n',a);
    if(b==std::string::npos){result.push_back({text.substr(a),""});break;}
    const bool cr=b>a && text[b-1]=='\r';
    result.push_back({text.substr(a,b-a-(cr?1:0)),cr?"\r\n":"\n"});
    a=b+1;
  }
  return result;
}
std::string Join(const std::vector<Line>& lines) {
  std::string result;
  for(const auto& line:lines){result+=line.body;result+=line.eol;}
  return result;
}
static int Index(const std::string& key) {
  for(size_t i=0;i<kUE3Keys.size();++i)
    if(Lower(kUE3Keys[i])==key)return int(i);
  return -1;
}
bool BoolIndex(int i) {return i>=0 && IsUE3BooleanKey(size_t(i));}
// Returns the exact bounds of a property inside a TEXTUREGROUP_ tuple.
// Never replace occurrences from comments, arbitrary prose or other keys.
static bool TupleField(const std::string& text,const std::string& field,size_t& begin,size_t& end) {
  const auto open=text.find('('),close=text.find(')',open);
  if(open==std::string::npos || close==std::string::npos)return false;
  size_t at=open+1;
  while(at<close) {
    const auto comma=text.find(',',at);
    const size_t stop=comma==std::string::npos?close:std::min(comma,close);
    const auto eq=text.find('=',at);
    if(eq!=std::string::npos && eq<stop && Lower(Trim(text.substr(at,eq-at)))==Lower(field)) {
      begin=eq+1;
      while(begin<stop && (text[begin]==' '||text[begin]=='\t'))++begin;
      end=stop;
      while(end>begin && (text[end-1]==' '||text[end-1]=='\t'))--end;
      return true;
    }
    if(stop==close)break;
    at=stop+1;
  }
  return false;
}
static int TextureMax(const std::string& line) {
  size_t first=0,last=0;
  if(!TupleField(line,"MaxLODSize",first,last))return -1;
  const auto value=line.substr(first,last-first);
  const char* begin=value.data();
  const char* end=begin+value.size();
  if(begin!=end && *begin=='+')++begin;
  int number=0;
  const auto parsed=std::from_chars(begin,end,number);
  return parsed.ec==std::errc{} && parsed.ptr==end &&
    number>0 && number<=1048576?number:-1;
}
bool TextureKey(const std::string& text) {
  const auto trimmed=Trim(text);
  if(trimmed.empty() || trimmed[0]=='#'||trimmed[0]==';')return false;
  const auto eq=trimmed.find('=');
  if(eq==std::string::npos)return false;
  const auto key=Lower(Trim(trimmed.substr(0,eq)));
  return key.size()>13 && key.compare(0,13,"texturegroup_")==0 &&
         trimmed.find("(",eq)!=std::string::npos;
}
bool TextureBounds(const std::string& line,int& minimum,int& maximum,
                   size_t& min_begin,size_t& min_end,size_t& max_begin,size_t& max_end) {
  if(!TupleField(line,"MaxLODSize",max_begin,max_end) ||
     !TupleField(line,"MinLODSize",min_begin,min_end))return false;
  maximum=TextureMax(line);
  const auto text=line.substr(min_begin,min_end-min_begin);
  const char* begin=text.data();
  const char* end=begin+text.size();
  if(begin!=end && *begin=='+')++begin;
  minimum=0;
  const auto parsed=std::from_chars(begin,end,minimum);
  if(parsed.ec!=std::errc{} || parsed.ptr!=end)return false;
  return minimum>0 && maximum>=minimum;
}
std::string TextureId(const std::string& section,const std::string& line,
                      std::map<std::string,int>& occurrences) {
  const auto name=Lower(section)+"\n"+Lower(Trim(line.substr(0,line.find('='))));
  return name+"\n"+std::to_string(occurrences[name]++);
}
bool Extract(const Line& line,bool& in_section,int& index,std::string& val) {
  auto s=Trim(line.body);
  if(s.size()>=3 && static_cast<unsigned char>(s[0])==0xef &&
     static_cast<unsigned char>(s[1])==0xbb &&
     static_cast<unsigned char>(s[2])==0xbf)s.erase(0,3);
  if(s.size()>2 && s[0]=='[') {
    const auto e=s.find(']');
    if(e!=std::string::npos)in_section=Lower(Trim(s.substr(1,e-1)))=="systemsettings";
    return false;
  }
  if(!in_section || s.empty() || s[0]==';' || s[0]=='#')return false;
  const auto eq=s.find('=');
  if(eq==std::string::npos)return false;
  index=Index(Lower(Trim(s.substr(0,eq))));
  if(index<0)return false;
  val=Trim(s.substr(eq+1));
  const auto comment=val.find_first_of(";#");
  if(comment!=std::string::npos)val=Trim(val.substr(0,comment));
  return true;
}
int Number(int i,const std::string& value) {
  const auto s=Lower(value);
  if(BoolIndex(i)) {if(s=="true"||s=="1")return 1;if(s=="false"||s=="0")return 0;return -1;}
  // Avoid throwing conversions: older i686 runtimes can terminate on a bad
  // INI value instead of unwinding correctly through mixed toolchain libraries.
  // Store draw distance in thousandths without truncating valid fractions.
  if(i==22 || i==6) {
    std::istringstream input(s);
    input.imbue(std::locale::classic());
    double parsed=0;
    char extra=0;
    if(!(input>>parsed) || (input>>extra) || !std::isfinite(parsed))return -1;
    if(i==22) {
      if(parsed<0.25 || parsed>2.0)return -1;
      const double scaled=parsed*1000.;
      const double rounded=std::round(scaled);
      return std::abs(scaled-rounded)<0.00001?int(rounded):-1;
    }
    const int percent=parsed>=50.0 && parsed<201.0?int(parsed):-1;
    return percent>=50 && percent<=200?percent:-1;
  }
  const char* begin=s.data();
  const char* end=begin+s.size();
  if(begin!=end && *begin=='+')++begin;
  int number=0;
  const auto parsed=std::from_chars(begin,end,number);
  if(parsed.ec!=std::errc{} || parsed.ptr!=end)return -1;
  if(i==7 && (number==1||number==2||number==4||number==8||number==16))return number;
  if(i==10 && number>=320 && number<=7680)return number;
  if(i==11 && number>=240 && number<=4320)return number;
  if(i==14 && number>=0 && number<=3)return number;
  if(i==21 && number>=0 && number<=2)return number;
  if((i==23 || i==24) && number>=32 && number<=4096)return number;
  return -1;
}
std::string ValueFor(int i,int v) {
  if(BoolIndex(i))return v?"True":"False";
  if(i==22) {
    std::ostringstream out;
    out<<std::fixed<<std::setprecision(3)<<double(v)/1000.;
    return out.str();
  }
  return std::to_string(v);
}
std::string ReplaceValue(const std::string& old,const std::string& after) {
  const auto eq=old.find('=');
  if(eq==std::string::npos)return old;
  const auto value=old.substr(eq+1);
  const auto first=value.find_first_not_of(" \t");
  const auto comment=value.find_first_of(";#",first==std::string::npos?0:first);
  size_t end=comment==std::string::npos?value.size():comment;
  while(end>0 && (value[end-1]==' '||value[end-1]=='\t'))--end;
  const std::string prefix=first==std::string::npos?"":value.substr(0,first);
  return old.substr(0,eq+1)+prefix+after+value.substr(end);
}
}
