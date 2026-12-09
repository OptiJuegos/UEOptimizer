#include "settings/modern/GraphicsEffects.h"
#include "settings/IniDocument.h"
#include <cmath>
#include <locale>
#include <sstream>
#include <vector>

namespace ueopt::ini {
void ReadGraphicsEffects(const std::string& original,AdvancedTweaks& tweaks) {
  tweaks.graphic_effect_detected.fill({});
  tweaks.graphic_quality_detected.fill({});
  std::array<int,kGraphicsEffects.size()> priorities{};
  std::array<int,kGraphicsQualityOptions.size()> quality_priorities{};
  std::string section;
  for(const auto& line:Split(original)) {
    const auto heading=Section(line.text);
    if(!heading.empty()) {section=heading;continue;}
    const int priority=section=="systemsettings"?3:
      section=="consolevariables"?2:
      section=="/script/engine.renderersettings"?1:0;
    if(priority==0) continue;
    const auto key=Key(line.text);
    if(key.empty()) continue;
    const auto value=Value(line.text);
    if(value.empty() || value.size()>32) continue;
    std::istringstream input(value);
    input.imbue(std::locale::classic());
    double numeric=0;
    char extra=0;
    if(!(input>>numeric) || (input>>extra) || !std::isfinite(numeric) ||
       numeric<-65536 || numeric>65536) continue;
    for(size_t i=0;i<kGraphicsEffects.size();++i) {
      if(numeric<0 || numeric>100 || key!=Lower(kGraphicsEffects[i].cvar) ||
         priority<priorities[i]) continue;
      tweaks.graphic_effect_detected[i]=value;
      priorities[i]=priority;
    }
    for(size_t i=0;i<kGraphicsQualityOptions.size();++i) {
      if(key!=Lower(kGraphicsQualityOptions[i].cvar) ||
         priority<quality_priorities[i]) continue;
      tweaks.graphic_quality_detected[i]=value;
      quality_priorities[i]=priority;
    }
  }
}

std::string ModifyGraphicsEffectsIni(const std::string& original,
                                     const AdvancedTweaks& tweaks) {
  std::vector<CVar> selected;
  for(size_t i=0;i<kGraphicsEffects.size();++i) {
    const int choice=tweaks.graphic_effect_choices[i];
    if(choice<0) continue;
    selected.push_back({kGraphicsEffects[i].cvar,
      choice==0?kGraphicsEffects[i].reduced_value:
                kGraphicsEffects[i].enabled_value});
  }
  for(size_t i=0;i<kGraphicsQualityOptions.size();++i) {
    const int choice=tweaks.graphic_quality_choices[i];
    if(choice<0) continue;
    selected.push_back({kGraphicsQualityOptions[i].cvar,
                        kGraphicsQualityOptions[i].values[size_t(choice)]});
  }
  if(selected.empty()) return original;
  auto modified=UpdateSelectedKeys(original,"SystemSettings",selected);
  // Existing project overrides must not contradict the explicit selection.
  for(const char* section:{"ConsoleVariables","/Script/Engine.RendererSettings"})
    modified=UpdateExistingKeys(modified,section,selected);
  return modified;
}
} // namespace ueopt::ini
