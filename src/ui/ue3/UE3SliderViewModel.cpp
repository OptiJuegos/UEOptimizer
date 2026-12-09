#include "UE3SliderViewModel.h"
#include "ui/TextCatalog.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <utility>

namespace ueopt {
UE3SliderDisplay DescribeUE3Slider(int index,const UE3Options& options,
    const UE3Values& detected,int lod_detected,
    const UE3TextureLODInfo& lod_info) {
  UE3SliderDisplay result;
  if(index!=6 && index!=7 && index!=10 && index!=12 && index!=14 &&
     (index<21 || index>24))
    return result;
  const int selected=index==12?options.texture_max_lod:options.chosen[size_t(index)];
  const int original=index==12?lod_detected:detected[size_t(index)];
  int actual=selected>=0?selected:original;
  if(actual<0)actual=index==6?100:index==7?4:index==10?1280:
    index==14?0:index==21?2:index==22?1000:4096;
  std::string name;
  constexpr std::array<int,5> aniso{{1,2,4,8,16}};
  constexpr std::array<std::pair<int,int>,8> resolutions{{
    {640,480},{800,600},{1024,768},{1280,720},
    {1366,768},{1600,900},{1920,1080},{2560,1440}}};
  if(index==6) {
    result.progress=std::max(0,std::min(100,(actual-50)*2));
    name=std::to_string(actual)+"%";
  } else if(index==7) {
    int step=0;
    while(step<4 && aniso[size_t(step)]<actual)++step;
    result.progress=step*25;
    name=std::to_string(actual)+"x";
  } else if(index==10) {
    int step=3;
    for(size_t i=0;i<resolutions.size();++i)
      if(resolutions[i].first==actual && resolutions[i].second==
         (options.chosen[11]>=0?options.chosen[11]:detected[11]))
        step=int(i);
    result.progress=step*100/7;
    const int y=selected>=0?options.chosen[11]:detected[11];
    name=std::to_string(actual)+" x "+std::to_string(y>0?y:720);
  } else if(index==12) {
    const int reference=selected>=0?selected:std::max(64,lod_info.highest);
    result.progress=int(std::lround(std::log2(
      double(std::max(64,std::min(16384,reference)))/64.)*12.5));
    result.progress=std::max(0,std::min(100,result.progress));
    if(selected>=0)name=Textf("ue3.slider_lod_selected",{
      std::to_string(selected),std::to_string(lod_info.groups)});
    else if(original==-2)name=Textf("ue3.slider_lod_mixed",{
      std::to_string(lod_info.lowest),std::to_string(lod_info.highest),
      std::to_string(lod_info.groups)});
    else name=Textf("ue3.slider_lod_detected",{
      std::to_string(original),std::to_string(lod_info.groups)});
  } else if(index==14) {
    result.progress=std::max(0,std::min(3,actual))*100/3;
    constexpr std::array<const char*,4> labels{{"ue3.particles_high","ue3.particles_medium","ue3.particles_low","ue3.particles_minimum"}};
    name=Text(labels[size_t(std::max(0,std::min(3,actual)))]);
  } else if(index==21) {
    result.progress=std::max(0,std::min(2,actual))*50;
    name=Text(actual==0?"ue3.detail.low":actual==1?"ue3.detail.medium":"ue3.detail.high");
  } else if(index==22) {
    result.progress=std::max(0,std::min(100,int(std::lround((actual-750)*100./1250.))));
    std::ostringstream out;
    out<<std::fixed<<std::setprecision(actual%10==0?2:3)<<double(actual)/1000.<<"x";
    name=out.str();
  } else if(index==23 || index==24) {
    result.progress=std::max(0,std::min(100,int(std::lround(
      std::log2(double(std::max(32,std::min(4096,actual)))/32.)*100./7.))));
    name=std::to_string(actual)+" px";
  }
  result.text=Textf(selected>=0?"ue3.slider_pending":"ue3.slider_detected",{name});
  return result;
}
}
