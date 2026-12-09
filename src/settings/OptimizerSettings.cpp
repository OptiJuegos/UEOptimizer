#include "OptimizerSettings.h"
#include "EngineIniStorage.h"
#include "IniDocument.h"
#include "IniDiagnostics.h"
#include "EngineIniWriter.h"
#include "settings/modern/GraphicsEffects.h"
#include "AdvancedTweakReader.h"
#include "game/GameScanner.h"
#include "game/modern/ModernConfigPaths.h"
#include <algorithm>
#include <map>

namespace ueopt {
namespace fs = std::filesystem;
namespace {
using ini::Lower;
using ini::Split;
using ini::Section;
using ini::Key;
using ini::Value;
using ini::ParseInt;
using ini::UpdateSelectedKeys;
using ini::ModifyIni;
using ini::ModifyAdvancedIni;
using settings_file::kMaxIni;
using settings_file::Fail;
using settings_file::Success;
using settings_file::IsNamed;
using settings_file::Inspect;
using settings_file::ReadFile;
using settings_file::ValidEncoding;
using settings_file::ValidEnginePath;
using settings_file::WriteWithEngineBackup;
} // namespace

fs::path FindEngineIni(const ScanResult& scan) {
  const auto folder=modern_config::SelectFolder(scan);
  return folder.empty()?fs::path{}:folder/"Engine.ini";
}
bool ApplySettings(const fs::path& ini, const OptimizationSettings& settings,
                   std::string* error) {
  if (!ValidateSettings(settings, error) || !ValidEnginePath(ini, error)) return false;
  if(std::none_of(settings.write_graphics.begin(),settings.write_graphics.end(),
                  [](bool selected){return selected;})) {
    Success(error);return true;
  }
  bool present=false;
  if(!Inspect(ini,present,error)) return false;
  std::string original;
  if (present && (!ReadFile(ini, kMaxIni, original, error) ||
                  !ValidEncoding(original, error))) return false;
  const auto updated = ModifyIni(original, settings);
  return WriteWithEngineBackup(ini,original,updated,present,error);
}
bool LoadAdvancedTweaks(const fs::path& ini,AdvancedTweaks& tweaks,std::string* error) {
  std::string bytes;
  if(!ReadFile(ini,kMaxIni,bytes,error)||!ValidEncoding(bytes,error)) return false;
  ini::ParseAdvancedTweaks(bytes,tweaks);
  Success(error);return true;
}
bool ApplyAdvancedTweaks(const fs::path& ini,const AdvancedTweaks& tweaks,
                         std::string* error) {
  if(!ValidateAdvancedTweaks(tweaks,error)||!ValidEnginePath(ini,error)) return false;
  if(tweaks.logging==-1 && std::all_of(tweaks.performance.begin(),
       tweaks.performance.end(),[](int level){return level==-1;}) &&
       !tweaks.write_view_distance && !tweaks.write_shadow_resolution &&
       !tweaks.write_anti_aliasing && !tweaks.write_particle_spawn &&
       !tweaks.write_volumetric_fog && !tweaks.write_depth_of_field &&
       !tweaks.write_max_anisotropy && !tweaks.write_lens_flare &&
       !tweaks.write_light_shafts &&
       !tweaks.write_chromatic_aberration && !tweaks.write_pso_cache &&
       !tweaks.write_pso_startup_mode && !tweaks.write_shader_async &&
       !tweaks.write_disable_gpu_crash_diagnostics &&
       !tweaks.write_parallel_experimental &&
       !tweaks.write_async_loading_limit &&
       !tweaks.write_texture_update_frames &&
       !tweaks.write_pso_background_batch_size &&
       !tweaks.write_texture_pool && !tweaks.write_texture_mip_bias &&
       !tweaks.write_grass_density && !tweaks.write_foliage_density &&
       !tweaks.write_film_grain && !tweaks.write_sharpen &&
       !tweaks.write_fog_grid && !tweaks.write_nanite_pixels &&
       !tweaks.write_pso_batch_size && !tweaks.write_pso_batch_time &&
      !HasSelectedGraphicsEffects(tweaks) &&
       std::none_of(tweaks.write_streaming_extras.begin(),
                    tweaks.write_streaming_extras.end(),
                    [](bool selected){return selected;})) {
    Success(error);return true;
  }
  bool present=false;
  if(!Inspect(ini,present,error)) return false;
  std::string original;
  if(present && (!ReadFile(ini,kMaxIni,original,error)||!ValidEncoding(original,error)))
    return false;
  return WriteWithEngineBackup(ini,original,ModifyAdvancedIni(original,tweaks),present,error);
}
bool ApplySettingsAndTweaks(const fs::path& ini,const OptimizationSettings& settings,
                            const AdvancedTweaks& tweaks,std::string* error,bool force_dx11) {
  if(!ValidateSettings(settings,error)||!ValidateAdvancedTweaks(tweaks,error)||
     !ValidEnginePath(ini,error)) return false;
  bool present=false;
  if(!Inspect(ini,present,error)) return false;
  std::string original;
  if(present && (!ReadFile(ini,kMaxIni,original,error)||!ValidEncoding(original,error)))
    return false;
  const auto graphics=ModifyIni(original,settings);
  auto updated=ModifyAdvancedIni(graphics,tweaks);
  if(force_dx11)
    updated=UpdateSelectedKeys(updated,"/Script/WindowsTargetPlatform.WindowsTargetSettings",
                               {{"DefaultGraphicsRHI","DefaultGraphicsRHI_DX11"}});
  if(updated==original && std::none_of(settings.write_graphics.begin(),
       settings.write_graphics.end(),[](bool selected){return selected;})) {
    Success(error);return true;
  }
  return WriteWithEngineBackup(ini,original,updated,present,error);
}
bool PreviewSettingsAndTweaks(const fs::path& ini,const OptimizationSettings& settings,
                             const AdvancedTweaks& tweaks,std::string& preview,
                             std::string* error,bool force_dx11) {
  preview.clear();
  if(!ValidateSettings(settings,error) || !ValidateAdvancedTweaks(tweaks,error) ||
     !ValidEnginePath(ini,error)) return false;
  bool present=false;
  if(!Inspect(ini,present,error)) return false;
  std::string original;
  if(present && (!ReadFile(ini,kMaxIni,original,error) ||
                 !ValidEncoding(original,error))) return false;
  auto updated=ModifyAdvancedIni(ModifyIni(original,settings),tweaks);
  if(force_dx11)
    updated=UpdateSelectedKeys(updated,"/Script/WindowsTargetPlatform.WindowsTargetSettings",
      {{"DefaultGraphicsRHI","DefaultGraphicsRHI_DX11"}});
  // Keep the preview bounded. Values are compared by section and key, using
  // exactly the same generated INI as the writer without touching the disk.
  const auto collect=[](const std::string& text) {
    std::map<std::string,std::string> entries;
    std::string section;
    for(const auto& line:Split(text)) {
      const auto next=Section(line.text);
      if(!next.empty()){section=next;continue;}
      const auto key=Key(line.text);
      if(!key.empty())
        entries["["+section+"] "+key]=Value(line.text);
    }
    return entries;
  };
  const auto before=collect(original);
  const auto after=collect(updated);
  for(const auto& item:after) {
    const auto old=before.find(item.first);
    if(old!=before.end() && old->second==item.second) continue;
    if(preview.size()>10000) {preview+="... (vista previa limitada)\n";break;}
    preview+=item.first+" : "+
      (old==before.end()?"(nueva)":old->second)+" -> "+item.second+"\n";
  }
  if(preview.empty()) preview="Engine.ini: los valores seleccionados ya coinciden con el archivo.";
  const auto warnings=ini::DiagnoseEngineIni(original);
  if(!warnings.empty()) {
    preview+="\nDiagnostico Engine.ini (solo lectura):\n";
    for(size_t i=0;i<warnings.size() && i<32;++i)
      preview+="Linea "+std::to_string(warnings[i].line)+": "+
        warnings[i].message+"\n";
    if(warnings.size()>32) preview+="... mas advertencias omitidas.\n";
  }
  Success(error);
  return true;
}
bool LoadForcedDx11(const fs::path& ini,bool& forced,std::string* error) {
  std::string original;
  if(!ReadFile(ini,kMaxIni,original,error)||!ValidEncoding(original,error)) return false;
  bool inside=false,found=false;
  for(const auto& line:Split(original)) {
    const auto section=Section(line.text);
    if(!section.empty()) {
      inside=section=="/script/windowstargetplatform.windowstargetsettings";
      continue;
    }
    if(inside && Key(line.text)=="defaultgraphicsrhi") {
      forced=Lower(Value(line.text))=="defaultgraphicsrhi_dx11";
      found=true;
    }
  }
  if(!found) forced=false;
  Success(error);
  return true;
}
bool LoadEngineSettings(const fs::path& ini, OptimizationSettings& settings,
                        std::string* error) {
  std::string original;
  if (!ReadFile(ini, kMaxIni, original, error) ||
      !ValidEncoding(original, error)) return false;
  auto parsed = settings;
  bool inside = false;
  for (const auto& line : Split(original)) {
    const auto section = Section(line.text);
    if (!section.empty()) { inside = section == "systemsettings"; continue; }
    if (!inside) continue;
    const auto key = Key(line.text);
    int value = 0;
    if (!ParseInt(Value(line.text), value)) continue;
    if (key == "r.shadowquality") parsed.shadows = value > 0;
    else if (key == "r.motionblurquality") parsed.motion_blur = value > 0;
    else if (key == "r.bloomquality") parsed.bloom = value > 0;
    else if (key == "r.ambientocclusionlevels") parsed.ambient_occlusion = value > 0;
    else if (key == "r.ssr.quality") parsed.reflections = value > 0;
    else if (key == "r.screenpercentage" && value >= 50 && value <= 100)
      parsed.screen_percentage = value;
  }
  settings = parsed;
  Success(error);
  return true;
}
} // namespace ueopt
