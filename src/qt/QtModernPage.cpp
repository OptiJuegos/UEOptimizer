#include "QtModernPage.h"
#include "QtAdvancedPanel.h"
#include "QtGraphicsPanel.h"
#include "QtProfileButton.h"
#include "QtSwitch.h"
#include "settings/modern/GraphicsEffects.h"
#include "ui/SettingsActions.h"
#include "ui/TextCatalog.h"
#include <QCheckBox>
#include <QComboBox>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSlider>
#include "QtJumpSlider.h"
#include <QSpinBox>
#include <QVBoxLayout>
#include <algorithm>
#include <system_error>
#include <utility>

namespace {
QFrame* Card(QWidget* parent) {
  auto* card=new QFrame(parent);
  card->setObjectName("card");
  return card;
}
QVBoxLayout* CardLayout(QFrame* card) {
  auto* layout=new QVBoxLayout(card);
  layout->setContentsMargins(24,19,24,24);
  layout->setSpacing(8);
  return layout;
}
QLabel* Text(const QString& title,const char* id,QWidget* parent) {
  auto* label=new QLabel(title,parent);
  label->setObjectName(id);
  label->setWordWrap(true);
  return label;
}
QLabel* Section(const QString& title,QVBoxLayout* layout,QWidget* parent) {
  auto* label=Text(title,"sectionHeading",parent);
  layout->addWidget(label);
  return label;
}
QString From(const std::string& value) {return QString::fromUtf8(value.c_str());}
constexpr std::array<std::pair<int,int>,8> kOutputResolutions{{
  {640,480},{800,600},{1024,768},{1280,720},{1366,768},{1600,900},
  {1920,1080},{2560,1440}
}};
}

QtModernPage::QtModernPage(const ueopt::ScanResult& scan,QWidget* parent)
  :QtSettingsPage(parent),engine_ini_(ueopt::FindEngineIni(scan)),
   display_ini_(ueopt::FindGameUserSettingsIni(scan)),
   generation_(scan.engine.generation),
   profile_(ueopt::PresetSettings(ueopt::OptimizationPreset::Balanced)) {
  profile_.write_graphics.fill(false);
  std::error_code ec;
  if(std::filesystem::is_regular_file(engine_ini_,ec)) {
    engine_valid_=ueopt::LoadEngineSettings(engine_ini_,profile_,&engine_error_);
    if(engine_valid_)
      engine_valid_=ueopt::LoadAdvancedTweaks(engine_ini_,tweaks_,&engine_error_);
    ueopt::LoadForcedDx11(engine_ini_,saved_force_dx11_);
  }
  if(std::filesystem::is_regular_file(display_ini_,ec))
    display_valid_=ueopt::LoadDisplaySettings(display_ini_,display_,&display_error_);
  detected_display_=display_;

  auto* layout=new QVBoxLayout(this);
  layout->setContentsMargins(0,0,0,0);
  layout->setSpacing(14);
  BuildProfiles(layout);
  BuildDisplay(layout);
  BuildQuality(layout);
  QtGraphicsSections sections;
  BuildBasicEffects(layout,sections);
  graphics_=new QtGraphicsPanel(engine_ini_,generation_,this,&sections);
  graphics_->hide();
  graphics_->SetChangedCallback([this](bool){NotifyChanged();});
  advanced_=new QtAdvancedPanel(tweaks_,generation_,[this]{
    advanced_changed_=advanced_->HasChanges();
    NotifyChanged();
  },this,&sections);
  graphics_->AddMemoryOptions(advanced_->MemoryLayout());
  layout->addWidget(advanced_);
  UpdateControls();
}

bool QtModernPage::HasEngineChanges() const {
  return engine_changed_ || advanced_changed_ || force_dx11_ ||
         (graphics_ && graphics_->HasChanges());
}

bool QtModernPage::HasChanges() const {
  return HasEngineChanges() || display_changed_;
}

void QtModernPage::UpdateDisplayChanged() {
  UpdateDisplayChoices();
  const auto& a=display_;
  const auto& b=detected_display_;
  display_changed_=display_preset_staged_ || a.width!=b.width ||
    a.height!=b.height || a.fullscreen_mode!=b.fullscreen_mode ||
    a.vsync!=b.vsync || a.dynamic_resolution!=b.dynamic_resolution ||
    a.fps_limit!=b.fps_limit || a.quality!=b.quality ||
    a.resolution_quality!=b.resolution_quality;
  NotifyChanged();
}

void QtModernPage::UpdateDisplayChoices() {
  int nearest=0;
  long long shortest=-1;
  bool exact=false;
  for(size_t i=0;i<kOutputResolutions.size();++i) {
    const long long dx=display_.width-kOutputResolutions[i].first;
    const long long dy=display_.height-kOutputResolutions[i].second;
    const long long distance=dx*dx+dy*dy;
    if(shortest<0 || distance<shortest) {
      shortest=distance;
      nearest=int(i);
    }
    if(distance==0) exact=true;
  }
  {
    QSignalBlocker block(output_resolution_);
    output_resolution_->setValue(nearest);
  }
  output_resolution_value_->setText(
    QString::fromUtf8("%1 x %2%3").arg(display_.width).arg(display_.height).arg(
      exact?QString():QString::fromUtf8(" (personalizada)")));
  for(size_t i=0;i<mode_buttons_.size();++i) {
    QSignalBlocker block(mode_buttons_[i]);
    mode_buttons_[i]->setChecked(display_.fullscreen_mode==int(i));
  }
  constexpr std::array<int,6> kFpsChoices{{0,30,60,120,144,240}};
  for(size_t i=0;i<fps_buttons_.size();++i) {
    QSignalBlocker block(fps_buttons_[i]);
    fps_buttons_[i]->setChecked(display_.fps_limit==kFpsChoices[i]);
  }
  for(size_t i=0;i<rhi_buttons_.size();++i) {
    QSignalBlocker block(rhi_buttons_[i]);
    rhi_buttons_[i]->setChecked(force_dx11_==bool(i));
  }
}

ueopt::AdvancedTweaks QtModernPage::MergedTweaks() const {
  auto merged=tweaks_;
  if(graphics_) {
    const auto& effects=graphics_->PendingTweaks();
    merged.graphic_effect_choices=effects.graphic_effect_choices;
    merged.graphic_quality_choices=effects.graphic_quality_choices;
    if(effects.write_film_grain) {
      merged.film_grain=effects.film_grain;
      merged.write_film_grain=true;
    }
  }
  return merged;
}

bool QtModernPage::Preview(std::string& result,std::string* error) {
  result.clear();
  if(HasEngineChanges()) {
    if(!engine_valid_) {if(error) *error=engine_error_;return false;}
    if(engine_ini_.empty()) {
      if(error) *error="No se encontro una ruta Engine.ini del juego.";
      return false;
    }
    if(!ueopt::PreviewSettingsAndTweaks(engine_ini_,profile_,MergedTweaks(),
                                       result,error,force_dx11_)) return false;
    result="Engine.ini:\n"+result;
  }
  if(display_changed_) {
    if(!display_valid_) {if(error) *error=display_error_;return false;}
    if(display_ini_.empty()) {
      if(error) *error="No se encontro una ruta GameUserSettings.ini del juego.";
      return false;
    }
    std::string display_preview;
    if(!ueopt::PreviewAllDisplaySettings(display_ini_,display_,display_preview,error))
      return false;
    result+="\nGameUserSettings.ini:\n"+display_preview;
  }
  if(result.empty()) result="No hay modificaciones pendientes.";
  if(error) error->clear();
  return true;
}

bool QtModernPage::Apply(std::string* error) {
  std::string preview;
  if(!Preview(preview,error)) return false;
  if(HasEngineChanges() &&
     !ueopt::ApplySettingsAndTweaks(engine_ini_,profile_,MergedTweaks(),error,
                                   force_dx11_)) return false;
  if(display_changed_ &&
     !ueopt::SaveAllDisplaySettings(display_ini_,display_,error)) return false;
  engine_changed_=false;
  display_changed_=false;
  display_preset_staged_=false;
  advanced_changed_=false;
  profile_.write_graphics.fill(false);
  ueopt::AdvancedTweaks updated;
  if(!engine_ini_.empty() && ueopt::LoadAdvancedTweaks(engine_ini_,updated))
    tweaks_=std::move(updated);
  if(advanced_) advanced_->SyncAfterApply();
  detected_display_=display_;
  if(graphics_) graphics_->ClearPending();
  NotifyChanged();
  return true;
}

bool QtModernPage::Restore(std::string* error) {
  std::string engine_error,display_error;
  const bool restored_engine=!engine_ini_.empty() &&
    ueopt::RestoreBackup(engine_ini_,&engine_error);
  const bool restored_display=!display_ini_.empty() &&
    ueopt::RestoreDisplaySettings(display_ini_,&display_error);
  if(error) {
    error->clear();
    if(!restored_engine) *error+="Engine.ini: "+engine_error+"\n";
    if(!restored_display) *error+="GameUserSettings.ini: "+display_error;
  }
  return restored_engine || restored_display;
}

bool QtModernPage::SavePreset(const std::filesystem::path& path,std::string* error) {
  return ueopt::SavePreset(path,profile_,error);
}

bool QtModernPage::LoadPreset(const std::filesystem::path& path,std::string* error) {
  if(!ueopt::LoadPreset(path,profile_,error)) return false;
  engine_changed_=true;
  UpdateControls();
  NotifyChanged();
  return true;
}

void QtModernPage::StagePreset(ueopt::OptimizationPreset preset) {
  ueopt::ApplyVisualPreset(preset,detected_display_,profile_,display_);
  engine_changed_=true;
  display_preset_staged_=true;
  UpdateDisplayChanged();
  UpdateControls();
}

void QtModernPage::BuildProfiles(QVBoxLayout* layout) {
  auto* card=Card(this);
  auto* box=CardLayout(card);
  auto* heading=Text(QString::fromUtf8("Perfiles disponibles"),"profilesTitle",card);
  heading->setAlignment(Qt::AlignCenter);
  box->addWidget(heading);
  auto* buttons=new QHBoxLayout();
  buttons->setSpacing(10);
  for(const auto& option:std::array<std::pair<ueopt::OptimizationPreset,std::pair<const char*,const char*>>,3>{{
     {ueopt::OptimizationPreset::Ultra,{"Ultra optimizado",
       "Reduce resolución, texturas, efectos y vegetación."}},
     {ueopt::OptimizationPreset::Balanced,{"Equilibrado",
       "Buena imagen sin exigir tantos recursos."}},
     {ueopt::OptimizationPreset::Quality,{"Calidad",
       "Más efectos y resolución interna completa."}}
  }}) {
    auto* button=new QtProfileButton(QString::fromUtf8(option.second.first),
                                    QString::fromUtf8(option.second.second),card);
    button->setChecked(option.first==ueopt::OptimizationPreset::Balanced);
    QObject::connect(button,&QPushButton::clicked,this,
                     [this,option]{StagePreset(option.first);});
    buttons->addWidget(button);
  }
  box->addLayout(buttons);
  layout->addWidget(card);
}

void QtModernPage::BuildBasicEffects(QVBoxLayout* layout,QtGraphicsSections& sections) {
  auto* card=Card(this);
  card->setProperty("modernSection","graphics");
  auto* box=CardLayout(card);
  box->addWidget(Text(QString::fromUtf8("Opciones gráficas"),"cardLabel",card));
  box->addWidget(Text(QString::fromUtf8(
    "Personalizá las sombras, el antialiasing, la niebla y los efectos visuales. "
    "Solo se guardan las opciones que modifiques."),"subtle",card));
  const auto add_group=[box,card](const char* id,const char* title,const char* hint) {
    auto* group=new QWidget(card);
    group->setObjectName(QString::fromLatin1("graphics-group-")+id);
    group->setProperty("graphicsGroup",true);
    auto* content=new QVBoxLayout(group);
    content->setContentsMargins(0,12,0,0);
    content->setSpacing(5);
    auto* heading=Text(QString::fromUtf8(title),"graphicsGroupTitle",group);
    heading->setAlignment(Qt::AlignHCenter);
    content->addWidget(heading);
    auto* description=Text(QString::fromUtf8(hint),"graphicsGroupHint",group);
    description->setAlignment(Qt::AlignHCenter);
    content->addWidget(description);
    box->addWidget(group);
    return content;
  };
  sections.shadows=add_group("shadows","Sombras",
    "Controlá las sombras, su distancia de dibujo y su resolución.");
  sections.antialiasing=add_group("antialiasing","Antialiasing",
    "Elegí el método y la calidad de suavizado de bordes.");
  sections.fog=add_group("fog","Niebla y atmósfera",
    "Ajustá la niebla, las nubes y los efectos atmosféricos.");
  sections.effects=add_group("effects","Efectos visuales",
    "Configurá reflejos, posprocesamiento y otros efectos de imagen.");
  sections.detail=add_group("detail","Distancias y calidad",
    "Regulá la visibilidad, el detalle y la calidad de los recursos.");
  sections.experimental=add_group("experimental","Opciones experimentales",
    "Estas funciones pueden no estar disponibles en todos los juegos.");
  struct BasicEffect {
    const char* name;
    const char* description;
    bool ueopt::OptimizationSettings::*field;
  };
  const std::array<BasicEffect,5> effects{{
    {"Sombras","Muestra las sombras proyectadas por objetos y luces. "
      "Desactivarlas puede mejorar el rendimiento.",&ueopt::OptimizationSettings::shadows},
    {"Desenfoque de movimiento","Difumina la imagen durante los movimientos "
      "de cámara y objetos; desactivarlo mejora la nitidez.",
      &ueopt::OptimizationSettings::motion_blur},
    {"Bloom","Añade un resplandor alrededor de las luces y las zonas "
      "muy brillantes de la escena.",&ueopt::OptimizationSettings::bloom},
    {"Oclusión ambiental","Oscurece rincones y uniones entre superficies "
      "para dar profundidad a la iluminación.",
      &ueopt::OptimizationSettings::ambient_occlusion},
    {"Reflejos en pantalla","Calcula reflejos usando la imagen visible. "
      "Desactivarlos puede reducir el uso de la GPU.",
      &ueopt::OptimizationSettings::reflections}
  }};
  for(size_t i=0;i<effects.size();++i) {
    auto* row=new QFrame(card);
    row->setObjectName("settingRow");
    auto* horizontal=new QHBoxLayout(row);
    horizontal->setContentsMargins(4,12,4,12);
    auto* details=new QVBoxLayout();
    details->setSpacing(3);
    details->addWidget(Text(QString::fromUtf8(effects[i].name),"settingName",row));
    auto* help=Text(QString::fromUtf8(effects[i].description),"hint",row);
    help->setObjectName("basic-effect-hint-"+QString::number(i));
    help->setProperty("description",true);
    details->addWidget(help);
    horizontal->addLayout(details,1);
    auto* toggle=new QtSwitch(row);
    graphics_controls_[i]=toggle;
    const auto field=effects[i].field;
    QObject::connect(toggle,&QAbstractButton::toggled,this,[this,i,field](bool on){
      profile_.*field=on;
      profile_.write_graphics[i]=true;
      engine_changed_=true;
      NotifyChanged();
    });
    horizontal->addWidget(toggle);
    (i==0?sections.shadows:sections.effects)->addWidget(row);
  }
  layout->addWidget(card);
}

void QtModernPage::BuildDisplay(QVBoxLayout* layout) {
  auto* card=Card(this);
  auto* box=CardLayout(card);
  box->addWidget(Text(QString::fromUtf8("Pantalla y resolución"),"cardLabel",card));
  box->addWidget(Text(QString::fromUtf8("Configura la salida de video"),"previewTitle",card));
  box->addWidget(Text(QString::fromUtf8(
    "La resolución de salida, el modo de pantalla y el límite de FPS se guardan en GameUserSettings.ini."),
    "subtle",card));
  Section(QString::fromUtf8("Resolución de salida"),box,card);
  auto* slider_heading=new QHBoxLayout();
  slider_heading->addWidget(Text(QString::fromUtf8("Deslizá para elegir una resolución"),
                                 "hint",card),1);
  output_resolution_value_=Text("","resolutionValue",card);
  slider_heading->addWidget(output_resolution_value_);
  box->addLayout(slider_heading);
  output_resolution_=new QtJumpSlider(Qt::Horizontal,card);
  output_resolution_->setObjectName("display-resolution-slider");
  output_resolution_->setRange(0,int(kOutputResolutions.size())-1);
  output_resolution_->setSingleStep(1);
  QObject::connect(output_resolution_,&QSlider::valueChanged,this,[this](int index){
    const auto size=kOutputResolutions[size_t(index)];
    display_.width=size.first;
    display_.height=size.second;
    {
      QSignalBlocker block(width_);
      width_->setValue(display_.width);
    }
    {
      QSignalBlocker block(height_);
      height_->setValue(display_.height);
    }
    UpdateDisplayChanged();
  });
  box->addWidget(output_resolution_);
  auto* markers=new QHBoxLayout();
  markers->addWidget(Text("640 x 480","resolutionMarker",card));
  markers->addStretch();
  markers->addWidget(Text("1280 x 720","resolutionMarker",card));
  markers->addStretch();
  markers->addWidget(Text("2560 x 1440","resolutionMarker",card));
  box->addLayout(markers);
  auto* sizes=new QHBoxLayout();
  width_=new QSpinBox(card);
  height_=new QSpinBox(card);
  width_->setObjectName("display-width");
  height_->setObjectName("display-height");
  width_->setRange(640,7680);
  height_->setRange(480,4320);
  width_->setSuffix(" px");
  height_->setSuffix(" px");
  sizes->addWidget(Text(QString::fromUtf8("Resolución personalizada"),"hint",card));
  sizes->addWidget(width_);
  sizes->addWidget(Text("×","hint",card));
  sizes->addWidget(height_);
  sizes->addStretch();
  box->addLayout(sizes);
  QObject::connect(width_,static_cast<void(QSpinBox::*)(int)>(&QSpinBox::valueChanged),
                   this,[this](int value){display_.width=value;UpdateDisplayChanged();});
  QObject::connect(height_,static_cast<void(QSpinBox::*)(int)>(&QSpinBox::valueChanged),
                   this,[this](int value){display_.height=value;UpdateDisplayChanged();});

  Section(QString::fromUtf8("Modo de pantalla"),box,card);
  auto* mode=new QHBoxLayout();
  const std::array<const char*,3> names{{
    "Pantalla completa","Sin bordes","Ventana"
  }};
  for(size_t i=0;i<names.size();++i) {
    auto* button=new QPushButton(QString::fromUtf8(names[i]),card);
    button->setObjectName("displayChoice");
    button->setCheckable(true);
    mode_buttons_[i]=button;
    QObject::connect(button,&QPushButton::clicked,this,[this,i]{
      display_.fullscreen_mode=int(i);
      UpdateDisplayChanged();
    });
    mode->addWidget(button);
  }
  mode->addStretch();
  box->addLayout(mode);
  Section(QString::fromUtf8("API gráfica (RHI)"),box,card);
  auto* rhi=new QHBoxLayout();
  const std::array<const char*,2> rhi_names{{
    "Mantener actual","Forzar DirectX 11"
  }};
  for(size_t i=0;i<rhi_names.size();++i) {
    auto* button=new QPushButton(QString::fromUtf8(rhi_names[i]),card);
    button->setObjectName("displayChoice");
    button->setCheckable(true);
    rhi_buttons_[i]=button;
    QObject::connect(button,&QPushButton::clicked,this,[this,i]{
      force_dx11_=i==1;
      UpdateDisplayChoices();
      NotifyChanged();
    });
    rhi->addWidget(button);
  }
  rhi->addStretch();
  box->addLayout(rhi);
  box->addWidget(Text(QString::fromUtf8(
    "Opcional: Forzar DirectX 11 añade un override a Engine.ini solo al aplicar."),
    "warningHint",card));
  for(const auto& option:
      std::array<std::pair<const char*,bool ueopt::DisplaySettings::*>,2>{{
      {"VSync",&ueopt::DisplaySettings::vsync},
      {"Resolución dinámica",&ueopt::DisplaySettings::dynamic_resolution}}}) {
    auto* line=new QHBoxLayout();
    line->addWidget(Text(QString::fromUtf8(option.first),"settingName",card),1);
    auto* toggle=new QtSwitch(card);
    toggle->setChecked(display_.*option.second);
    QObject::connect(toggle,&QAbstractButton::toggled,this,
      [this,field=option.second](bool on){display_.*field=on;
        UpdateDisplayChanged();});
    line->addWidget(toggle);
    box->addLayout(line);
  }
  Section(QString::fromUtf8("Límite de FPS"),box,card);
  auto* fps_choices=new QHBoxLayout();
  constexpr std::array<int,6> kFpsValues{{0,30,60,120,144,240}};
  for(size_t i=0;i<kFpsValues.size();++i) {
    auto* button=new QPushButton(kFpsValues[i]==0?
      QString::fromUtf8("Sin límite"):QString::number(kFpsValues[i]),card);
    button->setObjectName("displayChoice");
    button->setCheckable(true);
    fps_buttons_[i]=button;
    QObject::connect(button,&QPushButton::clicked,this,[this,i]{
      constexpr std::array<int,6> values{{0,30,60,120,144,240}};
      display_.fps_limit=values[i];
      {
        QSignalBlocker block(fps_);
        fps_->setValue(display_.fps_limit);
      }
      UpdateDisplayChanged();
    });
    fps_choices->addWidget(button);
  }
  fps_choices->addStretch();
  box->addLayout(fps_choices);
  auto* fps_row=new QHBoxLayout();
  fps_row->addWidget(Text(QString::fromUtf8("FPS personalizados"),"hint",card));
  fps_=new QSpinBox(card);
  fps_->setObjectName("display-fps");
  fps_->setRange(0,500);
  QObject::connect(fps_,static_cast<void(QSpinBox::*)(int)>(&QSpinBox::valueChanged),
                   this,[this](int number){display_.fps_limit=number;UpdateDisplayChanged();});
  fps_row->addWidget(fps_);
  fps_row->addStretch();
  box->addLayout(fps_row);
  if(saved_force_dx11_)
    box->addWidget(Text(QString::fromUtf8("El Engine.ini actual ya contiene un override de DX11."),
                        "hint",card));
  layout->addWidget(card);
}

void QtModernPage::BuildQuality(QVBoxLayout* layout) {
  auto* card=Card(this);
  auto* box=CardLayout(card);
  box->addWidget(Text(QString::fromUtf8("Calidad avanzada de Unreal Engine"),
                      "cardLabel",card));
  box->addWidget(Text(QString::fromUtf8("Rendimiento y calidad por categoría"),
                      "previewTitle",card));
  box->addWidget(Text(QString::fromUtf8(
    "Solo se escribirán las calidades que selecciones o las establecidas por un perfil."),
    "hint",card));
  Section(QString::fromUtf8("Perfiles rápidos de calidad"),box,card);
  auto* preset_row=new QHBoxLayout();
  const std::array<std::pair<const char*,int>,3> presets{{
    {"Bajo consumo",0},{"Equilibrado",1},{"Alta calidad",3}
  }};
  for(size_t i=0;i<presets.size();++i) {
    auto* button=new QPushButton(QString::fromUtf8(presets[i].first),card);
    button->setObjectName(QString::fromLatin1("quality-preset-%1").arg(i));
    button->setProperty("displayChoice",true);
    button->setCheckable(true);
    quality_presets_[i]=button;
    const int level=presets[i].second;
    QObject::connect(button,&QPushButton::clicked,this,[this,level]{
      display_.quality.fill(level);
      UpdateQualityControls();
      UpdateDisplayChanged();
    });
    preset_row->addWidget(button);
  }
  preset_row->addStretch();
  box->addLayout(preset_row);
  for(size_t i=0;i<ueopt::kScalabilityKeys.size();++i) {
    const auto index=i;
    auto* row=new QFrame(card);
    row->setObjectName("qualityRow");
    auto* horizontal=new QHBoxLayout(row);
    horizontal->setContentsMargins(3,12,3,12);
    horizontal->setSpacing(16);
    const auto key="quality."+std::to_string(i)+".name";
    auto* details=new QVBoxLayout();
    details->setSpacing(4);
    details->addWidget(Text(From(ueopt::Strings().Get(key,
        ueopt::kScalabilityKeys[i])),"settingName",row));
    details->addWidget(Text(From(ueopt::Strings().Get(
        "quality."+std::to_string(i)+".description")),"hint",row));
    quality_status_[i]=Text("","qualityDetected",row);
    quality_status_[i]->setObjectName(
      QString::fromLatin1("quality-detected-%1").arg(i));
    quality_status_[i]->setProperty("qualityDetected",true);
    details->addWidget(quality_status_[i]);
    auto* reset=new QPushButton(QString::fromUtf8("Restablecer valor detectado"),row);
    reset->setObjectName(QString::fromLatin1("quality-reset-%1").arg(i));
    reset->setProperty("qualityReset",true);
    quality_reset_[i]=reset;
    QObject::connect(reset,&QPushButton::clicked,this,[this,index]{
      display_.quality[index]=detected_display_.quality[index];
      UpdateQualityControls();
      UpdateDisplayChanged();
    });
    details->addWidget(reset,0,Qt::AlignLeft);
    horizontal->addLayout(details,1);
    auto* options=new QHBoxLayout();
    options->setSpacing(6);
    for(int level=0;level<4;++level) {
      auto* button=new QPushButton(From(ueopt::Strings().Get(
        "quality.level."+std::to_string(level))),row);
      button->setObjectName(
        QString::fromLatin1("quality-%1-%2").arg(i).arg(level));
      button->setProperty("qualityOption",true);
      button->setCheckable(true);
      quality_buttons_[i][level]=button;
      QObject::connect(button,&QPushButton::clicked,this,[this,index,level]{
        display_.quality[index]=level;
        UpdateQualityControls();
        UpdateDisplayChanged();
      });
      options->addWidget(button);
    }
    horizontal->addLayout(options);
    box->addWidget(row);
  }
  Section(QString::fromUtf8("Resolución interna"),box,card);
  box->addWidget(Text(QString::fromUtf8(
    "Escala de renderizado: 100% es resolución nativa."),"hint",card));
  auto* internal_line=new QHBoxLayout();
  internal_resolution_=new QtJumpSlider(Qt::Horizontal,card);
  internal_resolution_->setRange(50,100);
  internal_value_=Text("", "sliderValue",card);
  QObject::connect(internal_resolution_,&QSlider::valueChanged,this,
    [this](int value){
      internal_value_->setText(QString::number(value)+"%");
      profile_.screen_percentage=value;
      profile_.write_graphics[ueopt::kGraphicsScreenPercentage]=true;
      display_.resolution_quality=value;
      engine_changed_=true;
      UpdateDisplayChanged();
    });
  internal_line->addWidget(internal_resolution_,1);
  internal_line->addWidget(internal_value_);
  box->addLayout(internal_line);
  layout->addWidget(card);
}

void QtModernPage::UpdateQualityControls() {
  for(size_t i=0;i<quality_buttons_.size();++i) {
    const int value=display_.quality[i];
    const int original=detected_display_.quality[i];
    for(int level=0;level<4;++level) {
      QSignalBlocker block(quality_buttons_[i][level]);
      quality_buttons_[i][level]->setChecked(
        value==level || (value<0 && level==1));
    }
    quality_status_[i]->setText(value<0?
      QString::fromUtf8("Predeterminado (1) · sin clave en el INI"):
      value==4?QString::fromUtf8("Nivel 4 detectado"):
      QString::fromUtf8("Nivel %1%2").arg(value).arg(
        value==original?QString::fromUtf8(" detectado"):QString::fromUtf8(" seleccionado")));
    quality_reset_[i]->setVisible(value!=original);
  }
  constexpr std::array<int,3> levels{{0,1,3}};
  for(size_t i=0;i<quality_presets_.size();++i) {
    const bool active=std::all_of(display_.quality.begin(),display_.quality.end(),
      [level=levels[i]](int value){return value==level;});
    QSignalBlocker block(quality_presets_[i]);
    quality_presets_[i]->setChecked(active);
  }
}

void QtModernPage::UpdateControls() {
  {
    QSignalBlocker block(width_);
    width_->setValue(display_.width);
  }
  {
    QSignalBlocker block(height_);
    height_->setValue(display_.height);
  }
  {
    QSignalBlocker block(fps_);
    fps_->setValue(display_.fps_limit);
  }
  UpdateDisplayChoices();
  {
    QSignalBlocker block(internal_resolution_);
    internal_resolution_->setValue(profile_.screen_percentage);
    internal_value_->setText(QString::number(profile_.screen_percentage)+"%");
  }
  UpdateQualityControls();
  const bool values[]{profile_.shadows,profile_.motion_blur,profile_.bloom,
                      profile_.ambient_occlusion,profile_.reflections};
  for(size_t i=0;i<graphics_controls_.size();++i) {
    QSignalBlocker block(graphics_controls_[i]);
    graphics_controls_[i]->setChecked(values[i]);
  }
}
