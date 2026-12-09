#include "QtUE3Page.h"
#include "QtProfileButton.h"
#include "QtSwitch.h"
#include "ui/TextCatalog.h"
#include "input/SliderInput.h"
#include "ui/ue3/UE3SliderViewModel.h"
#include <QApplication>
#include <QDesktopWidget>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSlider>
#include "QtJumpSlider.h"
#include <QSpinBox>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>
#include <utility>

namespace {
QLabel* Label(const QString& value,const char* id,QWidget* parent) {
  auto* label=new QLabel(value,parent);
  label->setObjectName(id);
  label->setWordWrap(true);
  return label;
}
void Heading(QVBoxLayout* layout,const QString& text,QWidget* parent) {
  layout->addWidget(Label(text,"sectionHeading",parent));
}
QString From(const std::string& value) {return QString::fromUtf8(value.c_str());}
QString Tr(const std::string& key,const std::string& fallback) {
  return From(ueopt::Strings().Get(key,fallback));
}
const char* SectionKey(size_t index) {
  switch(index) {
    case 0: return "ue3.graphics.effects";
    case 7: return "ue3.graphics.quality";
    case 12: return "ue3.graphics.details";
    case 17: return "ue3.graphics.extra_effects";
    case 20: return "ue3.graphics.extra_shadows";
    case 21: return "ue3.graphics.draw_distance";
    case 23: return "ue3.graphics.shadow_resolution";
    case 25: return "ue3.graphics.extra_postprocess";
    case 29: return "ue3.graphics.extra_details";
    case 31: return "ue3.graphics.extra_lighting";
    case 35: return "ue3.graphics.extra_geometry";
    case 38: return "ue3.graphics.extra_composite";
    default: return nullptr;
  }
}
std::pair<QString,QString> SliderMarkers(int index) {
  switch(index) {
    case 6: return {"50%","100%"};
    case 7: return {"1x","16x"};
    case 10: return {"640 x 480","2560 x 1440"};
    case 12: return {"64 px","16384 px"};
    case 14: return {QString::fromUtf8("Alta (0)"),QString::fromUtf8("Mínima (3)")};
    case 21: return {"0","2"};
    case 22: return {"0.75x","2.00x"};
    case 23: case 24: return {"32 px","4096 px"};
    default: return {};
  }
}
}

QtUE3Page::QtUE3Page(const ueopt::ScanResult& scan,QWidget* parent)
  :QtSettingsPage(parent) {
  for(const auto& config:scan.configs)
    if(config.category=="UE3 SystemSettings" && config.source=="Seleccion manual") {
      ini_=config.path;
      break;
    }
  if(ini_.empty())
    for(const auto& config:scan.configs)
      if(config.category=="UE3 SystemSettings") {ini_=config.path;break;}
  if(!ini_.empty()) {
    loaded_=ueopt::LoadUE3Settings(ini_,detected_,&error_,&available_);
    if(loaded_) {
      ueopt::LoadUE3Fullscreen(ini_,fullscreen_detected_,fullscreen_available_);
      ueopt::LoadUE3TextureMaxLOD(ini_,lod_detected_,nullptr,
                                 &lod_available_,&lod_info_);
    }
  }
  auto* layout=new QVBoxLayout(this);
  layout->setContentsMargins(0,0,0,0);
  layout->setSpacing(14);

  auto* profiles=new QFrame(this);
  profiles->setObjectName("card");
  profiles->setProperty("ue3Section","profiles");
  auto* profile_layout=new QVBoxLayout(profiles);
  profile_layout->setContentsMargins(24,20,24,24);
  auto* profile_heading=Label(QString::fromUtf8("Perfiles de Unreal Engine 3"),
                              "profilesTitle",profiles);
  profile_heading->setAlignment(Qt::AlignCenter);
  profile_layout->addWidget(profile_heading);
  auto* buttons=new QHBoxLayout();
  buttons->setSpacing(10);
  for(const auto& choice:
      std::array<std::pair<const char*,ueopt::UE3VisualPreset>,3>{{
      {"Ultra optimizado",ueopt::UE3VisualPreset::Ultra},
      {"Equilibrado",ueopt::UE3VisualPreset::Balanced},
      {"Calidad",ueopt::UE3VisualPreset::Quality}}}) {
    const QString description=choice.second==ueopt::UE3VisualPreset::Ultra?
      QString::fromUtf8("Prioriza el rendimiento y reduce los efectos."):
      choice.second==ueopt::UE3VisualPreset::Balanced?
      QString::fromUtf8("Equilibrio entre imagen y rendimiento."):
      QString::fromUtf8("Prioriza la calidad visual.");
    auto* button=new QtProfileButton(QString::fromUtf8(choice.first),description,profiles);
    button->setChecked(choice.second==ueopt::UE3VisualPreset::Balanced);
    QObject::connect(button,&QPushButton::clicked,this,
                     [this,choice]{StagePreset(choice.second);});
    buttons->addWidget(button);
  }
  profile_layout->addLayout(buttons);
  layout->addWidget(profiles);
  if(!loaded_) {
    auto* warning=new QFrame(this);
    warning->setObjectName("card");
    auto* contents=new QVBoxLayout(warning);
    contents->addWidget(Label(ini_.empty()?
      QString::fromUtf8("No se encontró un archivo *SystemSettings.ini reconocido.") :
      From(error_),"hint",warning));
    layout->addWidget(warning);
    return;
  }

  auto* screen=new QFrame(this);
  screen->setObjectName("card");
  screen->setProperty("ue3Section","screen");
  auto* screen_layout=new QVBoxLayout(screen);
  screen_layout->setContentsMargins(24,20,24,24);
  Heading(screen_layout,Tr("ue3.resolution.title","Resolución UE3"),screen);
  screen_layout->addWidget(Label(Tr("ue3.resolution.description",""),
    "hint",screen));
  if(available_[10] && available_[11] &&
     detected_[10]>=640 && detected_[11]>=480) {
    AddSlider(screen_layout,10);
    auto* custom=new QFrame(screen);
    custom->setObjectName("ue3CustomResolution");
    auto* custom_layout=new QVBoxLayout(custom);
    custom_layout->setContentsMargins(16,12,16,12);
    custom_layout->setSpacing(8);
    custom_layout->addWidget(Label(Tr("ue3.resolution.custom","Personalizada"),
      "settingName",custom));
    auto* row=new QHBoxLayout();
    row->setSpacing(10);
    width_=new QSpinBox(custom);
    height_=new QSpinBox(custom);
    width_->setObjectName("ue3-res-width");
    height_->setObjectName("ue3-res-height");
    width_->setRange(640,7680);
    height_->setRange(480,4320);
    width_->setFixedWidth(132);
    height_->setFixedWidth(132);
    width_->setValue(detected_[10]);
    height_->setValue(detected_[11]);
    row->addWidget(width_);
    row->addWidget(Label("×","hint",custom));
    row->addWidget(height_);
    auto* button=new QPushButton(QString::fromUtf8("Seleccionar"),custom);
    button->setObjectName("ue3-res-apply");
    button->setMinimumWidth(128);
    resolution_apply_=button;
    QObject::connect(button,&QPushButton::clicked,this,[this]{
      if(ueopt::SetUE3Resolution(options_,detected_,available_,
                                width_->value(),height_->value())) {
        UpdateControls();
        NotifyChanged();
      }
    });
    row->addWidget(button);
    row->addStretch();
    custom_layout->addLayout(row);
    custom_layout->addWidget(Label(Tr("ue3.resolution.detected",
      "Se mantiene la resolución detectada hasta que elijas otra."),"hint",custom));
    screen_layout->addWidget(custom);
  } else {
    screen_layout->addWidget(Label(Tr("ue3.resolution.missing",
      "Faltan ResX y ResY; no se agregarán claves."),"warningHint",screen));
  }
  if(available_[6] && detected_[6]>=0) {
    AddSlider(screen_layout,6);
  }
  if(fullscreen_available_) {
    auto* row=new QHBoxLayout();
    row->addWidget(Label(QString::fromUtf8("Pantalla completa"),"settingName",screen),1);
    auto* toggle=new QtSwitch(screen);
    toggle->setObjectName("ue3-fullscreen");
    toggle->setChecked(fullscreen_detected_==1);
    QObject::connect(toggle,&QAbstractButton::toggled,this,[this](bool on){
      if(ueopt::SetUE3Fullscreen(options_,fullscreen_detected_,fullscreen_available_,on)) {
        UpdateControls();
        NotifyChanged();
      }
    });
    fullscreen_=toggle;
    row->addWidget(toggle);
    screen_layout->addLayout(row);
    auto* state=new QHBoxLayout();
    fullscreen_status_=Label("","hint",screen);
    fullscreen_status_->setObjectName("ue3-fullscreen-status");
    state->addWidget(fullscreen_status_,1);
    fullscreen_reset_=new QPushButton(Tr("ue3.graphics.keep","Conservar"),screen);
    fullscreen_reset_->setObjectName("ue3-fullscreen-keep");
    fullscreen_reset_->setProperty("qualityReset",true);
    QObject::connect(fullscreen_reset_,&QPushButton::clicked,this,[this]{
      options_.fullscreen=-1;
      UpdateControls();
      NotifyChanged();
    });
    state->addWidget(fullscreen_reset_);
    screen_layout->addLayout(state);
    screen_layout->addWidget(Label(Tr("ue3.resolution.fullscreen_hint",""),
      "hint",screen));
  }
  screen_layout->addWidget(Label(Tr("ue3.resolution.warning",
    "Cerrá el juego antes de aplicar cambios de pantalla."),"warningHint",screen));
  layout->addWidget(screen);

  auto* graphics=new QFrame(this);
  graphics->setObjectName("card");
  graphics->setProperty("ue3Section","graphics");
  auto* graphics_layout=new QVBoxLayout(graphics);
  graphics_layout->setContentsMargins(24,20,24,24);
  Heading(graphics_layout,Tr("ue3.graphics.title","Opciones gráficas UE3"),graphics);
  bool section_has_controls=false;
  const char* section_key=nullptr;
  for(size_t i=0;i<ueopt::kUE3Keys.size();++i) {
    if(const auto* next=SectionKey(i)) {
      section_key=next;
      section_has_controls=false;
    }
    if(!available_[i] || i==6 || i==10 || i==11) continue;
    const bool boolean=ueopt::IsUE3BooleanKey(i) &&
      (detected_[i]==0 || detected_[i]==1);
    const bool numeric=ueopt::IsUE3NumericKey(i) && detected_[i]>=0;
    if(!boolean && !numeric) continue;
    if(!section_has_controls && section_key) {
      Heading(graphics_layout,Tr(section_key,section_key),graphics);
      if(i==21)
        graphics_layout->addWidget(Label(Tr("ue3.graphics.visibility_warning",""),
          "warningHint",graphics));
      if(i==25 || i==35)
        graphics_layout->addWidget(Label(Tr("ue3.graphics.extra_warning",""),
          "warningHint",graphics));
      section_has_controls=true;
    }
    if(boolean) {
      AddBoolean(graphics_layout,i);
    } else AddSlider(graphics_layout,int(i));
  }
  if(lod_available_) {
    Heading(graphics_layout,Tr("ue3.lod.warning_title",
      "Límite global de texturas"),graphics);
    graphics_layout->addWidget(Label(Tr("ue3.lod.warning",""),
      "warningHint",graphics));
    AddSlider(graphics_layout,12);
  }
  layout->addWidget(graphics);
  UpdateControls();
}

void QtUE3Page::AddBoolean(QVBoxLayout* layout,size_t index) {
  auto* row=new QFrame(this);
  row->setObjectName("settingRow");
  auto* line=new QHBoxLayout(row);
  line->setContentsMargins(4,12,4,12);
  auto* details=new QVBoxLayout();
  const std::string key="ue3.option."+std::to_string(index);
  details->addWidget(Label(From(ueopt::Strings().Get(key+".name",
    ueopt::kUE3Keys[index])),"settingName",row));
  details->addWidget(Label(From(ueopt::Strings().Get(key+".description")),"hint",row));
  line->addLayout(details,1);
  auto* toggle=new QtSwitch(row);
  switches_[index]=toggle;
  toggle->setChecked(detected_[index]==1);
  toggle->setObjectName("ue3-toggle-"+QString::number(index));
  QObject::connect(toggle,&QAbstractButton::toggled,this,[this,index](bool on){
    if(ueopt::SetUE3BooleanOption(options_,detected_,available_,index,on)) {
      UpdateControls();
      NotifyChanged();
    }
  });
  line->addWidget(toggle);
  if(index>=ueopt::kUE3ExtraEffectFirst) {
    auto* keep=new QPushButton(Tr("ue3.graphics.keep","Conservar"),row);
    keep->setObjectName("ue3-extra-keep-"+QString::number(index));
    keep->setProperty("qualityReset",true);
    extra_reset_[index]=keep;
    QObject::connect(keep,&QPushButton::clicked,this,[this,index]{
      options_.chosen[index]=-1;
      UpdateControls();
      NotifyChanged();
    });
    line->addWidget(keep);
  }
  layout->addWidget(row);
}

void QtUE3Page::AddSlider(QVBoxLayout* layout,int index) {
  auto* row=new QFrame(this);
  row->setObjectName("settingRow");
  auto* box=new QVBoxLayout(row);
  box->setContentsMargins(4,12,4,12);
  box->setSpacing(8);
  const auto prefix="ue3.slider."+std::to_string(index);
  box->addWidget(Label(Tr(prefix+".name",index==12?"MaxLODSize":
      ueopt::kUE3Keys[size_t(index)]),"settingName",row));
  box->addWidget(Label(Tr(prefix+".description",""),"hint",row));
  auto* header=new QHBoxLayout();
  auto* status=Label("","resolutionValue",row);
  status->setObjectName("ue3-slider-value-"+QString::number(index));
  slider_status_[size_t(index)]=status;
  header->addWidget(status,1);
  auto* keep=new QPushButton(Tr("ue3.graphics.keep","Conservar"),row);
  keep->setObjectName("ue3-slider-keep-"+QString::number(index));
  keep->setProperty("qualityReset",true);
  slider_reset_[size_t(index)]=keep;
  QObject::connect(keep,&QPushButton::clicked,this,[this,index]{
    if(index==12) options_.texture_max_lod=-1;
    else {
      options_.chosen[size_t(index)]=-1;
      if(index==10) options_.chosen[11]=-1;
    }
    UpdateControls();
    NotifyChanged();
  });
  header->addWidget(keep);
  box->addLayout(header);
  auto* slider=new QtJumpSlider(Qt::Horizontal,row);
  slider->setRange(0,100);
  slider->setMinimumHeight(30);
  slider->setObjectName("ue3-slider-"+QString::number(index));
  sliders_[size_t(index)]=slider;
  QObject::connect(slider,&QSlider::valueChanged,this,[this,index](int value){
    if(ueopt::UpdateUE3SliderFromFraction(options_,detected_,lod_info_,
                                         index,value/100.f)) {
      UpdateControls();
      NotifyChanged();
    }
  });
  box->addWidget(slider);
  const auto markers=SliderMarkers(index);
  auto* ends=new QHBoxLayout();
  ends->addWidget(Label(markers.first,"resolutionMarker",row));
  ends->addStretch();
  ends->addWidget(Label(markers.second,"resolutionMarker",row));
  box->addLayout(ends);
  layout->addWidget(row);
  const auto display=ueopt::DescribeUE3Slider(index,options_,
    detected_,lod_detected_,lod_info_);
  {
    QSignalBlocker blocker(slider);
    slider->setValue(display.progress);
  }
  status->setText(From(display.text));
  keep->setVisible(false);
}

void QtUE3Page::StagePreset(ueopt::UE3VisualPreset preset) {
  if(!loaded_) return;
  const auto desktop=QApplication::desktop()->screenGeometry(this).size();
  if(ueopt::SelectUE3VisualPreset(options_,detected_,available_,preset,
       desktop.width(),desktop.height())) {
    UpdateControls();
    NotifyChanged();
  }
}

void QtUE3Page::UpdateControls() {
  if(fullscreen_) {
    QSignalBlocker block(fullscreen_);
    fullscreen_->setEnabled(fullscreen_available_);
    fullscreen_->setChecked((options_.fullscreen>=0?
      options_.fullscreen:fullscreen_detected_)==1);
    fullscreen_reset_->setVisible(options_.fullscreen>=0);
    fullscreen_reset_->setEnabled(fullscreen_available_);
    const int mode=options_.fullscreen>=0?
      options_.fullscreen:fullscreen_detected_;
    fullscreen_status_->setText(!fullscreen_available_?
      QString::fromUtf8("No disponible en SystemSettings.ini"):
      (options_.fullscreen>=0?
      QString::fromUtf8("Pendiente: "):QString::fromUtf8("Detectado: "))+
      Tr(mode==1?"ue3.resolution.fullscreen_on":
        "ue3.resolution.fullscreen_off",""));
  }
  if(width_ && height_) {
    QSignalBlocker w(width_);
    QSignalBlocker h(height_);
    const bool resolution_available=available_[10] && available_[11] &&
      detected_[10]>=640 && detected_[11]>=480;
    width_->setEnabled(resolution_available);
    height_->setEnabled(resolution_available);
    resolution_apply_->setEnabled(resolution_available);
    width_->setRange(std::min(640,detected_[10]),
                     std::max(7680,detected_[10]));
    height_->setRange(std::min(480,detected_[11]),
                      std::max(4320,detected_[11]));
    width_->setSpecialValueText(detected_[10]<0?
      QString::fromUtf8("No disponible"):QString());
    height_->setSpecialValueText(detected_[11]<0?
      QString::fromUtf8("No disponible"):QString());
    width_->setValue(options_.chosen[10]>=0?options_.chosen[10]:detected_[10]);
    height_->setValue(options_.chosen[11]>=0?options_.chosen[11]:detected_[11]);
  }
  for(size_t i=0;i<switches_.size();++i) {
    if(switches_[i]) {
      QSignalBlocker blocker(switches_[i]);
      switches_[i]->parentWidget()->setEnabled(available_[i] &&
        (detected_[i]==0 || detected_[i]==1));
      switches_[i]->setChecked((options_.chosen[i]>=0?
        options_.chosen[i]:detected_[i])==1);
    }
    if(extra_reset_[i])
      extra_reset_[i]->setVisible(options_.chosen[i]>=0);
    if(sliders_[i]) {
      const bool available=i==12?lod_available_:
        (i==10?available_[10] && available_[11] &&
          detected_[10]>=640 && detected_[11]>=480:
          available_[i] && detected_[i]>=0);
      sliders_[i]->parentWidget()->setEnabled(available);
      QSignalBlocker blocker(sliders_[i]);
      if(available) {
        const auto display=ueopt::DescribeUE3Slider(int(i),options_,
          detected_,lod_detected_,lod_info_);
        sliders_[i]->setValue(display.progress);
        slider_status_[i]->setText(From(display.text));
      } else slider_status_[i]->setText(
        QString::fromUtf8("No disponible en SystemSettings.ini"));
      slider_reset_[i]->setVisible(
        i==12?options_.texture_max_lod>=0:options_.chosen[i]>=0);
    }
  }
}

bool QtUE3Page::SyncFromDisk(std::string* error) {
  ueopt::UE3Values values{};
  ueopt::UE3Presence present{};
  int fullscreen=-1;
  bool fullscreen_available=false;
  int lod=-1;
  bool lod_available=false;
  ueopt::UE3TextureLODInfo info;
  if(!ueopt::LoadUE3Settings(ini_,values,error,&present) ||
     !ueopt::LoadUE3Fullscreen(ini_,fullscreen,fullscreen_available,error) ||
     !ueopt::LoadUE3TextureMaxLOD(ini_,lod,error,&lod_available,&info))
    return false;
  if(!present[10] || !present[11]) {
    present[10]=false;
    present[11]=false;
  }
  const auto before=options_;
  ueopt::DiscardUnavailableUE3Options(options_,present,lod_available);
  if(!fullscreen_available)options_.fullscreen=-1;
  detected_=values;
  available_=present;
  fullscreen_detected_=fullscreen;
  fullscreen_available_=fullscreen_available;
  lod_detected_=lod;
  lod_available_=lod_available;
  lod_info_=info;
  UpdateControls();
  if(before.chosen!=options_.chosen ||
     before.texture_max_lod!=options_.texture_max_lod ||
     before.fullscreen!=options_.fullscreen)NotifyChanged();
  return true;
}

bool QtUE3Page::HasChanges() const {
  return std::any_of(options_.chosen.begin(),options_.chosen.end(),
                     [](int v){return v>=0;}) ||
    options_.texture_max_lod>=0 || options_.fullscreen>=0;
}

bool QtUE3Page::Preview(std::string& result,std::string* error) {
  if(!loaded_) {if(error) *error=error_;return false;}
  if(!SyncFromDisk(error))return false;
  return ueopt::PreviewUE3Settings(ini_,options_,result,error);
}

bool QtUE3Page::Apply(std::string* error) {
  if(!loaded_) {if(error) *error=error_;return false;}
  if(!SyncFromDisk(error))return false;
  if(!ueopt::ApplyUE3Settings(ini_,options_,error)) return false;
  options_={};
  if(!SyncFromDisk(error)) return false;
  NotifyChanged();
  return true;
}

bool QtUE3Page::Restore(std::string* error) {
  if(!loaded_) {
    if(error) *error=ini_.empty()?"Falta un SystemSettings.ini reconocido.":error_;
    return false;
  }
  if(!ueopt::RestoreUE3Settings(ini_,error)) return false;
  options_={};
  if(!SyncFromDisk(error)) return false;
  NotifyChanged();
  return true;
}
