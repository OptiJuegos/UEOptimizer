#include "AdvancedTweakReader.h"
#include "IniDocument.h"
#include "settings/modern/GraphicsEffects.h"
#include <array>
#include <cmath>
#include <locale>
#include <sstream>

namespace ueopt::ini {
void ParseAdvancedTweaks(const std::string& bytes, AdvancedTweaks& tweaks) {
  AdvancedTweaks loaded;
  std::string section;
  for(const auto& line:Split(bytes)) {
    const auto candidate=Section(line.text);
    if(!candidate.empty()) {section=candidate;continue;}
    const auto key=Key(line.text);
    if(section=="core.log" && key=="global") {
      const auto value=Lower(Value(line.text));
      loaded.logging=value=="none"||value=="off"||value=="all off"?0:
                      value=="error"?1:value=="warning"?2:-1;
    }
    if(section=="systemsettings") {
      for(size_t i=0;i<kStreamingExtraKeys.size();++i) {
        if(key!=Lower(kStreamingExtraKeys[i])) continue;
        int value=0;
        if(ParseInt(Value(line.text),value) && (value==0 || value==1))
          loaded.streaming_extras[i]=value;
        break;
      }
      for(size_t i=0;i<kAdvancedTweakKeys.size();++i) {
        if(key!=Lower(kAdvancedTweakKeys[i])) continue;
        loaded.performance[i]=Lower(Value(line.text))==Lower(kAdvancedTweakValues[i])?0:-1;
      }
      if(key=="r.viewdistancescale") {
        const auto raw=Value(line.text);
        std::istringstream input(raw);
        input.imbue(std::locale::classic());
        double number=0;
        char extra=0;
        if((input>>number) && !(input>>extra) && std::isfinite(number) &&
           number>0.0 && number<=100.0)
          loaded.view_distance_percent=static_cast<int>(std::lround(number*100.0));
      } else if(key=="r.shadow.maxresolution") {
        int number=0;
        if(ParseInt(Value(line.text),number) && number>0 && number<=32768)
          loaded.shadow_resolution=number;
      } else if(key=="r.antialiasingmethod") {
        int method=0;
        if(ParseInt(Value(line.text),method) && method>=0 && method<=4)
          loaded.anti_aliasing_method=method;
      } else if(key=="r.emitterspawnratescale") {
        std::istringstream input(Value(line.text));
        input.imbue(std::locale::classic());
        double value=0;
        char extra=0;
        if((input>>value) && !(input>>extra) && std::isfinite(value) &&
           value>=0 && value<=100)
          loaded.particle_spawn_percent=static_cast<int>(std::lround(value*100.0));
      } else if(key=="r.volumetricfog") {
        int value=0;
        if(ParseInt(Value(line.text),value) && value>=0 && value<=32)
          loaded.volumetric_fog=value;
      } else if(key=="r.depthoffieldquality") {
        int value=0;
        if(ParseInt(Value(line.text),value) && value>=0 && value<=4)
          loaded.depth_of_field_quality=value;
      } else if(key=="r.maxanisotropy") {
        int value=0;
        if(ParseInt(Value(line.text),value) && value>=1 && value<=16)
          loaded.max_anisotropy=value;
      } else if(key=="r.lensflarequality") {
        int value=0;
        if(ParseInt(Value(line.text),value) && value>=0 && value<=3)
          loaded.lens_flare_quality=value;
      } else if(key=="r.lightshaftquality") {
        int value=0;
        if(ParseInt(Value(line.text),value) && (value==0 || value==1))
          loaded.light_shaft_quality=value;
      } else if(key=="r.scenecolorfringequality") {
        int value=0;
        if(ParseInt(Value(line.text),value) && value>=0 && value<=1)
          loaded.chromatic_aberration_quality=value;
      } else if(key=="r.shaderpipelinecache.enabled") {
        int value=0;
        if(ParseInt(Value(line.text),value) && (value==0 || value==1))
          loaded.pso_cache_enabled=value;
      } else if(key=="r.shaderpipelinecache.startupmode") {
        int value=0;
        if(ParseInt(Value(line.text),value) && value>=0 && value<=3)
          loaded.pso_startup_mode=value;
      } else if(key=="s.asyncloadingtimelimit") {
        std::istringstream input(Value(line.text));
        input.imbue(std::locale::classic());
        double value=0;
        char extra=0;
        if((input>>value) && !(input>>extra) && std::isfinite(value) &&
           value>=0.0 && value<=100.0)
          loaded.async_loading_limit_ms=value;
      } else if(key=="r.streaming.framesforfullupdate") {
        int value=0;
        if(ParseInt(Value(line.text),value) && value>=0 && value<=10000)
          loaded.texture_update_frames=value;
      } else if(key=="r.shaderpipelinecache.backgroundbatchsize") {
        int value=0;
        if(ParseInt(Value(line.text),value) && value>=0 && value<=10000)
          loaded.pso_background_batch_size=value;
      } else if(key=="r.filmgrain") {
        int value=0;
        if(ParseInt(Value(line.text),value) && (value==0 || value==1))
          loaded.film_grain=value;
      } else if(key=="r.tonemapper.sharpen" || key=="r.nanite.maxpixelsperedge") {
        std::istringstream input(Value(line.text));
        input.imbue(std::locale::classic());
        double value=0;
        char extra=0;
        if((input>>value) && !(input>>extra) && std::isfinite(value) &&
           value>=0.0 && value<=100.0) {
          const int tenths=static_cast<int>(std::lround(value*10.0));
          if(key=="r.tonemapper.sharpen") loaded.sharpen_tenths=tenths;
          else loaded.nanite_pixels_per_edge_tenths=tenths;
        }
      } else if(key=="r.volumetricfog.gridpixelsize") {
        int value=0;
        if(ParseInt(Value(line.text),value) && value>0 && value<=256)
          loaded.fog_grid_pixel_size=value;
      } else if(key=="r.shaderpipelinecache.batchsize") {
        int value=0;
        if(ParseInt(Value(line.text),value) && value>=0 && value<=10000)
          loaded.pso_batch_size=value;
      } else if(key=="r.shaderpipelinecache.batchtime") {
        int value=0;
        if(ParseInt(Value(line.text),value) && value>=0 && value<=10000)
          loaded.pso_batch_time_ms=value;
      } else if(key=="r.streaming.poolsize") {
        int value=0;
        if(ParseInt(Value(line.text),value) && value>=0 && value<=65536)
          loaded.texture_pool_mb=value;
      } else if(key=="r.streaming.mipbias") {
        int value=0;
        if(ParseInt(Value(line.text),value) && value>=0 && value<=16)
          loaded.texture_mip_bias=value;
      } else if(key=="grass.densityscale" || key=="foliage.densityscale") {
        std::istringstream input(Value(line.text));
        input.imbue(std::locale::classic());
        double value=0;
        char extra=0;
        if((input>>value) && !(input>>extra) && std::isfinite(value) &&
           value>=0.0 && value<=10.0) {
          const int percent=static_cast<int>(std::lround(value*100.0));
          if(key=="grass.densityscale") loaded.grass_density_percent=percent;
          else loaded.foliage_density_percent=percent;
        }
      }
    }
  }
  // Earlier user INIs can declare these exact CVars in RendererSettings,
  // ShaderPipelineCache or ConsoleVariables. Read them as fallback so the UI
  // reflects the file, while SystemSettings remains the explicit write target.
  // ConsoleVariables takes precedence over renderer/project defaults here;
  // neither establishes the effective runtime CVar priority of a Shipping game.
  std::array<int,6> fallback_priority{{0,0,0,0,0,0}};
  std::string fallback_section;
  for(const auto& line:Split(bytes)) {
    const auto next=Section(line.text);
    if(!next.empty()) {fallback_section=next;continue;}
    const int rank=fallback_section=="consolevariables"?2:
      (fallback_section=="/script/engine.renderersettings" ||
       fallback_section=="shaderpipelinecache")?1:0;
    if(!rank) continue;
    const auto key=Key(line.text);
    const auto raw=Value(line.text);
    const auto fallback_int=[&](size_t index,int& value,int min,int max) {
      if((value>=0 && fallback_priority[index]==0) || rank<fallback_priority[index]) return;
      int parsed=0;
      if(ParseInt(raw,parsed) && parsed>=min && parsed<=max) {
        value=parsed;
        fallback_priority[index]=rank;
      }
    };
    const auto fallback_decimal=[&](size_t index,int& value) {
      if((value>=0 && fallback_priority[index]==0) || rank<fallback_priority[index]) return;
      std::istringstream input(raw);
      input.imbue(std::locale::classic());
      double parsed=0;
      char extra=0;
      if((input>>parsed) && !(input>>extra) && std::isfinite(parsed) &&
         parsed>=0 && parsed<=100) {
        value=static_cast<int>(std::lround(parsed*10.0));
        fallback_priority[index]=rank;
      }
    };
    if(key=="r.filmgrain") fallback_int(0,loaded.film_grain,0,1);
    else if(key=="r.tonemapper.sharpen") fallback_decimal(1,loaded.sharpen_tenths);
    else if(key=="r.volumetricfog.gridpixelsize")
      fallback_int(2,loaded.fog_grid_pixel_size,1,256);
    else if(key=="r.nanite.maxpixelsperedge")
      fallback_decimal(3,loaded.nanite_pixels_per_edge_tenths);
    else if(key=="r.shaderpipelinecache.batchsize")
      fallback_int(4,loaded.pso_batch_size,0,10000);
    else if(key=="r.shaderpipelinecache.batchtime")
      fallback_int(5,loaded.pso_batch_time_ms,0,10000);
  }
  // Inspect the relevant INI sections without staging a write. A later
  // ConsoleVariables override takes precedence over RendererSettings, which
  // in turn takes precedence over SystemSettings for the status display.
  std::array<int,kGpuCrashDiagnosticKeys.size()> crash_priority{};
  std::string crash_section;
  for(const auto& line:Split(bytes)) {
    const auto heading=Section(line.text);
    if(!heading.empty()) {crash_section=heading;continue;}
    const int rank=crash_section=="consolevariables"?3:
      crash_section=="/script/engine.renderersettings"?2:
      crash_section=="systemsettings"?1:0;
    if(rank==0)continue;
    const auto key=Key(line.text);
    for(size_t i=0;i<kGpuCrashDiagnosticKeys.size();++i) {
      if(key!=Lower(kGpuCrashDiagnosticKeys[i]) || rank<crash_priority[i])continue;
      int value=-1;
      if(ParseInt(Value(line.text),value) && value>=0) {
        loaded.gpu_crash_diagnostics[i]=value;
        crash_priority[i]=rank;
      }
      break;
    }
  }
  std::array<int,kParallelExperimentalCount> parallel_priority{};
  std::string parallel_section;
  for(const auto& line:Split(bytes)) {
    const auto heading=Section(line.text);
    if(!heading.empty()) {parallel_section=heading;continue;}
    const int rank=parallel_section=="consolevariables"?3:
      parallel_section=="/script/engine.renderersettings"?2:
      parallel_section=="systemsettings"?1:0;
    if(!rank)continue;
    const auto key=Key(line.text);
    if(key.compare(0,10,"r.parallel")!=0)continue;
    for(size_t i=0;i<kParallelExperimentalCount;++i) {
      if(key!=Lower(kParallelExperimentalKeys[i]) || rank<parallel_priority[i])
        continue;
      int value=-1;
      if(ParseInt(Value(line.text),value) && value>=0) {
        loaded.parallel_detected[i]=value;
        parallel_priority[i]=rank;
      }
      break;
    }
  }
  ReadGraphicsEffects(bytes,loaded);
  tweaks=loaded;
}
} // namespace ueopt::ini
