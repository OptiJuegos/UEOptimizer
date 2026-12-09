#include "IniDiagnostics.h"
#include "IniDocument.h"
#include <cmath>
#include <locale>
#include <map>
#include <sstream>
#include <utility>

namespace ueopt::ini {
namespace {
bool NumericValue(const std::string& value,double& number) {
  std::istringstream input(value);
  input.imbue(std::locale::classic());
  char extra=0;
  return (input>>number) && !(input>>extra) && std::isfinite(number);
}

bool EditableRange(const std::string& key,double& minimum,double& maximum) {
  if(key=="r.screenpercentage") {minimum=50;maximum=100;}
  else if(key=="r.viewdistancescale") {minimum=0.02;maximum=1.50;}
  else if(key=="r.shadow.distancescale") {minimum=0.25;maximum=2.00;}
  else if(key=="r.fxaa.quality") {minimum=0;maximum=5;}
  else if(key=="r.aoglobaldfresolution") {minimum=64;maximum=512;}
  else return false;
  return true;
}
} // namespace

std::vector<IniDiagnostic> DiagnoseEngineIni(const std::string& bytes) {
  std::vector<IniDiagnostic> warnings;
  std::map<std::pair<std::string,std::string>,std::size_t> first_line;
  std::string section;
  std::size_t number=0;
  for(const auto& line:Split(bytes)) {
    ++number;
    const auto heading=Section(line.text);
    if(!heading.empty()) {section=heading;continue;}
    const auto body=Trim(line.text);
    if(body.empty() || body.front()==';' || body.front()=='#') continue;
    const auto key=Key(line.text);
    if(key.empty()) {
      if(section=="systemsettings" && body.rfind("r.",0)==0 &&
         body.find('=')==std::string::npos)
        warnings.push_back({number,"Asignacion de CVar sin '='."});
      continue;
    }
    if(section!="systemsettings" && section!="consolevariables" &&
       section!="/script/engine.renderersettings") continue;
    if(key.find('\\')!=std::string::npos)
      warnings.push_back({number,"Nombre de CVar con barra invertida: "+key});
    const auto first=first_line.emplace(
      std::make_pair(section,key),number);
    if(!first.second)
      warnings.push_back({number,"CVar duplicada: "+key+
        " (primera en linea "+std::to_string(first.first->second)+")."});
    double minimum=0,maximum=0;
    if(!EditableRange(key,minimum,maximum)) continue;
    const auto raw=Value(line.text);
    double numeric=0;
    if(!NumericValue(raw,numeric)) {
      warnings.push_back({number,"Valor numerico no valido para "+key+"."});
    } else if(numeric<minimum || numeric>maximum) {
      warnings.push_back({number,"Valor fuera del rango editable de UEOptimizer: "+
        key+"="+raw+"."});
    }
  }
  return warnings;
}
} // namespace ueopt::ini
