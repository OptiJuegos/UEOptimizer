#include "SliderInput.h"
#include <algorithm>
#include <cmath>

namespace ueopt {
bool SliderContains(const SliderBounds& b,int x,int y) {
  return x>=b.left && y>=b.top &&
    x<=b.left+b.width && y<=b.top+b.height;
}

float SliderFraction(int x,float left,float client_width) {
  return (x-left)/client_width;
}

std::string TweakTrackId(int index) {
  return index==5?"extra-async-track":
    index==6?"extra-textures-track":
    index==7?"extra-psobatch-track":
    index==8?"tweak-sharpen-track":
    index==9?"tweak-foggrid-track":
    index==10?"tweak-nanite-track":
    index==11?"extra-pso-size-track":
    index==12?"extra-pso-time-track":
    index==13?"graphic-quality-fxaa-quality-track":
    "tweak-"+std::to_string(index)+"-track";
}

std::pair<int,int> DisplayResolutionAt(float fraction) {
  constexpr std::array<std::pair<int,int>,8> resolutions{{
    {640,480},{800,600},{1024,768},{1280,720},
    {1366,768},{1600,900},{1920,1080},{2560,1440}}};
  const int index=std::max(0,std::min(7,int(std::round(fraction*7.f))));
  return resolutions[size_t(index)];
}

int ScreenPercentageAt(float fraction) {
  const int step=std::max(0,std::min(10,int(std::round(fraction*10.f))));
  return 50+step*5;
}

bool UpdateUE3SliderFromFraction(UE3Options& options,
    const UE3Values& detected,const UE3TextureLODInfo& lod_info,
    int index,float fraction) {
  // The original UI clamps before mapping; retain that choice for each path.
  fraction=std::max(0.f,std::min(1.f,fraction));
  int next=-1;
  if(index==6) {
    next=50+int(std::lround(fraction*50.f));
  } else if(index==7) {
    constexpr std::array<int,5> values{{1,2,4,8,16}};
    next=values[size_t(std::lround(fraction*4.f))];
  } else if(index==10) {
    const auto pair=DisplayResolutionAt(fraction);
    if((options.chosen[10]>=0?options.chosen[10]:detected[10])==pair.first &&
       (options.chosen[11]>=0?options.chosen[11]:detected[11])==pair.second)
      return false;
    const bool original=detected[10]==pair.first && detected[11]==pair.second;
    options.chosen[10]=original?-1:pair.first;
    options.chosen[11]=original?-1:pair.second;
  } else if(index==12) {
    // Logarithmic mapping gives fine low-end precision and supports arbitrary
    // integer limits, not just powers of two.
    next=fraction<=0.015f?64:
      fraction>=0.995f?16384:
      std::max(64,std::min(16384,
        int(std::lround(64.*std::pow(256.,double(fraction))))));
    const int selected=options.texture_max_lod>=0?
      options.texture_max_lod:lod_info.highest;
    if(next==selected) return false;
    options.texture_max_lod=next>=std::max(lod_info.highest,lod_info.original_highest) &&
      !lod_info.reduced_from_backup?-1:next;
  } else if(index==14) {
    next=int(std::lround(fraction*3.f));
  } else if(index==21) {
    next=int(std::lround(fraction*2.f));
  } else if(index==22) {
    // Thousandths for the INI float. Editable range: 0.75..2.00, 0.05 steps.
    // Legacy INI values below 0.75 remain readable and unchanged until edited.
    next=750+50*int(std::lround(fraction*25.f));
  } else if(index==23 || index==24) {
    next=32<<int(std::lround(fraction*7.f));
  } else return false;

  if(index==6 || index==7 || index==14 || (index>=21 && index<=24)) {
    const int original=detected[size_t(index)];
    const int selected=options.chosen[size_t(index)]>=0?
      options.chosen[size_t(index)]:original;
    if(selected==next) return false;
    options.chosen[size_t(index)]=next==original?-1:next;
  }
  return true;
}
}
