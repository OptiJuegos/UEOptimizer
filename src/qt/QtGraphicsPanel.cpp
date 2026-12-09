#include "QtGraphicsPanel.h"
#include "QtSwitch.h"
#include "settings/modern/GraphicsEffects.h"
#include "ui/TextCatalog.h"
#include <QComboBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include "QtJumpSlider.h"
#include <QSignalBlocker>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>
#include <system_error>
#include <utility>

namespace {
QString Utf8(const std::string& value) {return QString::fromUtf8(value.c_str());}
QString Translation(const std::string& key) {
  return Utf8(ueopt::Strings().Get(key));
}
QString FriendlyHint(QString hint,const char* cvar) {
  const std::pair<const char*,const char*> descriptions[]={{
    "r.ContactShadows","Dibuja pequeñas sombras donde los objetos están cerca entre sí."},{
    "r.Fog","Muestra la niebla normal del escenario."},{
    "r.EyeAdaptationQuality","Ajusta el brillo al pasar de zonas oscuras a zonas iluminadas."},{
    "r.RefractionQuality","Hace que el agua y otros materiales transparentes deformen la imagen."},{
    "r.DisableDistortion","Muestra deformaciones de la imagen, como el calor o algunos efectos de agua."},{
    "r.LightFunctionQuality","Permite que las luces proyecten patrones sobre los objetos."},{
    "r.SSS.Scale","Hace que la luz atraviese un poco la piel, la cera y otros materiales. Desactivarlo simplifica su aspecto."},{
    "r.SSS.HalfRes","Dibuja el efecto de luz en la piel con menos detalle para reducir el trabajo de la GPU."},{
    "r.DistanceFieldAO","Añade sombras suaves alrededor de los objetos. Puede consumir bastante GPU."},{
    "r.Tonemapper.Quality","Ajusta la calidad de los efectos finales de color e imagen."},{
    "r.DetailMode","Reduce el detalle de algunos objetos. Puede ocultar elementos importantes del escenario."},{
    "r.SkyAtmosphere","Dibuja el color y la iluminación del cielo. Desactivarlo puede cambiar mucho su aspecto."},{
    "r.VolumetricCloud.ShadowMap","Permite que las nubes proyecten sombras sobre el suelo en juegos UE5 compatibles."},{
    "r.VolumetricCloud.SkyAO","Permite que las nubes reduzcan parte de la luz del cielo en juegos UE5 compatibles."},{
    "r.VolumetricCloud","Dibuja nubes en 3D. Desactivarlas puede ahorrar GPU en juegos compatibles."},{
    "r.Shadow.DistanceScale","Reduce la distancia a la que aparecen las sombras. 1.00 es la distancia normal."},{
    "r.FXAA.Quality","Suaviza los bordes dentados. Cuanto mayor sea el nivel, mayor será la calidad. Solo funciona con FXAA."},{
    "r.AOGlobalDFResolution","Ajusta el detalle de los datos usados por algunas sombras e iluminaciones. Un valor bajo puede ahorrar memoria y trabajo de la GPU."}
  };
  for(const auto& entry:descriptions)
    if(QString::fromLatin1(cvar)==QString::fromLatin1(entry.first))
      return QString::fromUtf8(entry.second);
  const QString prefix=QString::fromLatin1(cvar)+". ";
  if(hint.startsWith(prefix,Qt::CaseInsensitive))
    hint.remove(0,prefix.size());
  return hint.trimmed().isEmpty()?QString::fromUtf8(
    "Este ajuste puede variar según la versión del motor y el juego."):hint;
}
QLabel* Description(const QString& value,QWidget* parent) {
  auto* label=new QLabel(value,parent);
  label->setWordWrap(true);
  label->setObjectName("hint");
  label->setProperty("description",true);
  return label;
}
void AddHeading(QVBoxLayout* layout,const QString& value) {
  auto* heading=new QLabel(value);
  heading->setObjectName("sectionHeading");
  layout->addWidget(heading);
}
int DetectedQualityChoice(const ueopt::GraphicsQualityOption& option,
                          const std::string& raw) {
  if(raw.empty()) return -1;
  bool valid=false;
  const double numeric=QString::fromStdString(raw).toDouble(&valid);
  if(!valid) return -1;
  for(size_t i=0;i<option.values.size();++i) {
    if(!option.values[i]) continue;
    if(std::abs(numeric-QString::fromLatin1(option.values[i]).toDouble())<0.00001)
      return int(i);
  }
  return -1;
}
bool IsStreamingQuality(const ueopt::GraphicsQualityOption& option) {
  const std::string key(option.cvar);
  return key.compare(0,12,"r.Streaming.")==0 || key=="r.TextureStreaming";
}
bool IsBinaryQuality(const ueopt::GraphicsQualityOption& option) {
  return IsStreamingQuality(option) && option.values[2]==nullptr;
}
bool IsMethodQuality(const ueopt::GraphicsQualityOption& option) {
  const std::string slug(option.slug);
  return slug=="dynamic-gi" || slug=="reflection-method";
}
QString QualityLabel(const ueopt::GraphicsQualityOption& option,int index) {
  if(std::string(option.slug)=="material-quality") {
    const char* labels[]={"Baja","Media","Alta"};
    return QString::fromUtf8(labels[index]);
  }
  const std::string slug(option.slug);
  if(slug=="dynamic-gi") {
    const char* labels[]={"Desactivada","Lumen","SSGI"};
    return QString::fromUtf8(labels[index]);
  }
  if(slug=="reflection-method") {
    const char* labels[]={"Sin método global","Lumen","SSR"};
    return QString::fromUtf8(labels[index]);
  }
  if(slug=="sss-quality") {
    const char* labels[]={"Automática","Baja","Alta"};
    return QString::fromUtf8(labels[index]);
  }
  if(slug=="foliage-force-lod" && index==0)return QString::fromUtf8("Automático");
  if(slug=="streaming-all-mips" || slug=="texture-streaming")
    return index==0?QString::fromUtf8("Desactivado"):QString::fromUtf8("Activado");
  if(slug=="streaming-screen-limit" && index==0)return QString::fromUtf8("Sin límite");
  return QString::fromLatin1(option.values[size_t(index)]);
}
}

QtGraphicsPanel::QtGraphicsPanel(const std::filesystem::path& engine_ini,
    ueopt::UnrealGeneration generation,QWidget* parent,
    const QtGraphicsSections* sections)
  :QWidget(parent),ini_(engine_ini),generation_(generation) {
  if(sections)controls_root_=parent;
  setAttribute(Qt::WA_StyledBackground,true);
  std::error_code ec;
  if(!ini_.empty() && std::filesystem::is_regular_file(ini_,ec))
    loaded_=ueopt::LoadAdvancedTweaks(ini_,tweaks_,&load_error_);

  if(sections) {
    for(size_t i=0;i<ueopt::kGraphicsEffects.size();++i) {
      const auto& effect=ueopt::kGraphicsEffects[i];
      if(std::string(effect.slug)=="particle-lights" ||
         !ueopt::GraphicsEffectAvailable(effect,generation_))continue;
      auto* group=effect.group==1?sections->shadows:
        effect.group==2?sections->fog:
        effect.group==0?sections->effects:sections->experimental;
      AddEffect(group,i);
    }
    AddQuality(sections->shadows,0);
    AddFxaa(sections->antialiasing);
    AddQuality(sections->detail,2);
    for(size_t i=3;i<ueopt::kGraphicsQualityOptions.size();++i) {
      const auto& option=ueopt::kGraphicsQualityOptions[i];
      if(!ueopt::GraphicsQualityAvailable(option,generation_) || IsStreamingQuality(option))continue;
      AddQuality(option.ue5_only?sections->experimental:
        option.group==0?sections->effects:
        option.group==1?sections->shadows:sections->detail,i);
    }
    AddFilmGrain(sections->effects);
    return;
  }

  auto* layout=new QVBoxLayout(this);
  layout->setSpacing(5);
  layout->setContentsMargins(24,20,24,24);
  AddHeading(layout,QString::fromUtf8("Opciones gráficas"));
  layout->addWidget(Description(QString::fromUtf8(
      "Los ajustes se leen de Engine.ini. Solo se escriben los que modifiques."),this));
  if(!loaded_)
    layout->addWidget(Description(Utf8(load_error_),this));
  if(!ueopt::GraphicsOptionsAvailable(generation_)) {
    layout->addWidget(Description(QString::fromUtf8(
      "Los controles de Unreal Engine 3 se migrarán en una etapa posterior."),this));
    layout->addStretch();
    return;
  }
  for(int group: {1,0,2,3}) {
    const char* title=group==1?"Iluminación y sombras":
                      group==0?"Postprocesamiento":
                      group==2?"Ambiente":"Experimentales";
    AddHeading(layout,QString::fromUtf8(title));
    for(size_t i=0;i<ueopt::kGraphicsEffects.size();++i) {
      const auto& effect=ueopt::kGraphicsEffects[i];
      if(std::string(effect.slug)!="particle-lights" &&
         effect.group==group && ueopt::GraphicsEffectAvailable(effect,generation_))
        AddEffect(layout,i);
    }
    for(size_t i=0;i<ueopt::kGraphicsQualityOptions.size();++i)
      if(i!=ueopt::kFxaaQualityIndex &&
         ueopt::kGraphicsQualityOptions[i].group==group &&
         ueopt::GraphicsQualityAvailable(ueopt::kGraphicsQualityOptions[i],generation_))
        AddQuality(layout,i);
    if(group==0) {
      AddFilmGrain(layout);
      AddFxaa(layout);
    }
  }
  layout->addStretch();
}

void QtGraphicsPanel::AddMemoryOptions(QVBoxLayout* layout) {
  if(!layout)return;
  for(size_t i=0;i<ueopt::kGraphicsQualityOptions.size();++i) {
    const auto& option=ueopt::kGraphicsQualityOptions[i];
    if(IsStreamingQuality(option) && ueopt::GraphicsQualityAvailable(option,generation_))
      AddQuality(layout,i);
  }
}

void QtGraphicsPanel::AddQuality(QVBoxLayout* layout,size_t index) {
  const auto& option=ueopt::kGraphicsQualityOptions[index];
  auto* row=new QFrame(this);
  row->setObjectName("settingRow");
  auto* details=new QVBoxLayout(row);
  details->setContentsMargins(4,12,4,12);
  details->setSpacing(8);
  const auto key=std::string("graphics.quality.")+option.slug;
  auto* title=new QLabel(Translation(key+".name"),row);
  title->setObjectName("settingName");
  title->setToolTip(QString::fromLatin1(option.cvar));
  auto* intro=new QVBoxLayout();
  intro->setSpacing(3);
  intro->addWidget(title);
  auto* hint=Description(FriendlyHint(Translation(key+".hint"),option.cvar),row);
  hint->setObjectName(QString::fromLatin1("graphic-quality-hint-")+option.slug);
  intro->addWidget(hint);
  details->addLayout(intro);
  auto* header=new QHBoxLayout();
  auto* status=Description("",row);
  status->setObjectName(QString::fromLatin1("graphic-quality-status-%1")
    .arg(QString::fromLatin1(option.slug)));
  status->setProperty("graphicStatus",true);
  header->addWidget(status,1);
  auto* reset=new QPushButton(QString::fromUtf8("Revertir"),row);
  reset->setObjectName(QString::fromLatin1("graphic-quality-reset-%1")
    .arg(QString::fromLatin1(option.slug)));
  reset->setProperty("qualityReset",true);
  reset->hide();
  QObject::connect(reset,&QPushButton::clicked,this,[this,index]{
    tweaks_.graphic_quality_choices[index]=-1;
    RefreshQualityChoice(index);
    Changed();
  });
  header->addWidget(reset);
  details->addLayout(header);
  const auto select=[this,index](int selected){
    if(selected<0)return;
    const auto& entry=ueopt::kGraphicsQualityOptions[index];
    const int detected=DetectedQualityChoice(entry,tweaks_.graphic_quality_detected[index]);
    tweaks_.graphic_quality_choices[index]=selected==detected?-1:selected;
    RefreshQualityChoice(index);
    Changed();
  };
  if(IsBinaryQuality(option)) {
    auto* toggle=new QtSwitch(row);
    toggle->setObjectName(QString::fromLatin1("graphic-quality-switch-")+option.slug);
    header->addWidget(toggle);
    QObject::connect(toggle,&QAbstractButton::toggled,this,[select](bool on){select(on?1:0);});
    layout->addWidget(row);
    RefreshQualityChoice(index);
    return;
  }
  if(IsMethodQuality(option)) {
    auto* combo=new QComboBox(row);
    combo->setObjectName(QString::fromLatin1("graphic-quality-method-")+option.slug);
    for(size_t i=0;i<option.values.size() && option.values[i];++i)
      combo->addItem(QualityLabel(option,int(i)));
    details->addWidget(combo);
    QObject::connect(combo,static_cast<void(QComboBox::*)(int)>(&QComboBox::currentIndexChanged),this,select);
    layout->addWidget(row);
    RefreshQualityChoice(index);
    return;
  }
  auto* slider=new QtJumpSlider(Qt::Horizontal,row);
  slider->setObjectName(QString::fromLatin1("graphic-quality-slider-%1")
    .arg(QString::fromLatin1(option.slug)));
  slider->setMinimumHeight(30);
  const int count=int(std::count_if(option.values.begin(),option.values.end(),
    [](const char* value){return value!=nullptr;}));
  slider->setRange(0,count-1);
  QObject::connect(slider,&QSlider::valueChanged,this,select);
  details->addWidget(slider);
  auto* markers=new QHBoxLayout();
  for(int i=0;i<count;++i) {
    if(i)markers->addStretch();
    markers->addWidget(Description(QualityLabel(option,i),row));
  }
  details->addLayout(markers);
  layout->addWidget(row);
  RefreshQualityChoice(index);
}

void QtGraphicsPanel::RefreshQualityChoice(size_t index) {
  const auto& option=ueopt::kGraphicsQualityOptions[index];
  const int detected=DetectedQualityChoice(option,
                                    tweaks_.graphic_quality_detected[index]);
  const int chosen=tweaks_.graphic_quality_choices[index];
  const auto slug=QString::fromLatin1(option.slug);
  const int visible=chosen>=0?chosen:detected;
  if(IsMethodQuality(option)) {
    if(auto* combo=controls_root_->findChild<QComboBox*>("graphic-quality-method-"+slug)) {
      QSignalBlocker block(combo);
      combo->setCurrentIndex(visible);
    }
  }
  if(IsBinaryQuality(option)) {
    if(auto* toggle=controls_root_->findChild<QtSwitch*>("graphic-quality-switch-"+slug)) {
      QSignalBlocker block(toggle);
      toggle->setChecked((visible>=0?visible:option.default_choice)==1);
    }
  }
  if(auto* slider=controls_root_->findChild<QSlider*>(
      QString::fromLatin1("graphic-quality-slider-%1").arg(slug))) {
    int progress=chosen>=0?chosen:detected;
    if(progress<0) {
      const auto raw=QString::fromStdString(tweaks_.graphic_quality_detected[index]);
      bool valid=false;
      const double value=raw.toDouble(&valid);
      double distance=-1;
      progress=index==0?3:std::string(option.slug)=="material-quality"?2:
        std::string(option.slug)=="translucency-resolution"?3:option.default_choice;
      if(valid)for(size_t i=0;i<option.values.size();++i) {
        if(!option.values[i])continue;
        const double candidate=std::abs(value-QString::fromLatin1(option.values[i]).toDouble());
        if(distance<0 || candidate<distance) {distance=candidate;progress=int(i);}
      }
    }
    QSignalBlocker block(slider);
    slider->setValue(progress);
  }
  if(auto* reset=controls_root_->findChild<QPushButton*>(
      QString::fromLatin1("graphic-quality-reset-%1").arg(slug)))
    reset->setVisible(chosen>=0);
  if(auto* status=controls_root_->findChild<QLabel*>(
      QString::fromLatin1("graphic-quality-status-%1").arg(slug))) {
    const auto& raw=tweaks_.graphic_quality_detected[index];
    status->setText(chosen>=0?
      QString::fromUtf8("Seleccionado: %1").arg(
        QualityLabel(option,chosen)):
      raw.empty()?QString::fromUtf8("Sin valor detectado"):
      detected<0?QString::fromUtf8("Actual: %1 (fuera de opciones)").arg(Utf8(raw)):
      QString::fromUtf8("Detectado: %1").arg(QualityLabel(option,detected)==
        QString::fromLatin1(option.values[size_t(detected)])?Utf8(raw):
        QualityLabel(option,detected)));
  }
}

void QtGraphicsPanel::AddEffect(QVBoxLayout* layout,size_t index) {
  const auto& effect=ueopt::kGraphicsEffects[index];
  const auto key=std::string("graphics.effects.")+effect.slug;
  auto* row=new QFrame(this);
  row->setObjectName("settingRow");
  auto* horizontal=new QHBoxLayout(row);
  horizontal->setContentsMargins(4,12,4,12);
  auto* detail=new QVBoxLayout();
  detail->setSpacing(3);
  auto* title=new QLabel(Translation(key+".name"),row);
  title->setObjectName("settingName");
  title->setToolTip(QString::fromLatin1(effect.cvar));
  if(std::string(effect.slug)=="sss")
    title->setText(QString::fromUtf8("Iluminación de piel y materiales (SSS)"));
  else if(std::string(effect.slug)=="sss-half-res")
    title->setText(QString::fromUtf8("Iluminación de piel a menor detalle"));
  else if(std::string(effect.slug)=="tonemapper")
    title->setText(QString::fromUtf8("Calidad de color y efectos finales"));
  else if(std::string(effect.slug)=="distance-field-ao")
    title->setText(QString::fromUtf8("Sombras ambientales de objetos"));
  detail->addWidget(title);
  auto* hint=Description(FriendlyHint(Translation(key+".hint"),effect.cvar),row);
  hint->setObjectName(QString::fromLatin1("graphic-effect-hint-")+effect.slug);
  detail->addWidget(hint);
  horizontal->addLayout(detail,1);

  const bool enabled=ueopt::GraphicsEffectIsOn(effect,-1,
                                               tweaks_.graphic_effect_detected[index]);
  if(std::string(effect.slug)=="tonemapper" ||
     std::string(effect.slug)=="detail-mode") {
    const auto slug=QString::fromLatin1(effect.slug);
    auto* header=new QHBoxLayout();
    auto* status=Description("",row);
    status->setObjectName("effect-status-"+slug);
    header->addWidget(status,1);
    auto* reset=new QPushButton(QString::fromUtf8("Revertir"),row);
    reset->setObjectName("effect-reset-"+slug);
    reset->setProperty("qualityReset",true);
    header->addWidget(reset);
    detail->addLayout(header);
    auto* slider=new QtJumpSlider(Qt::Horizontal,row);
    slider->setObjectName("effect-slider-"+slug);
    slider->setMinimumHeight(30);
    slider->setRange(0,1);
    detail->addWidget(slider);
    auto* markers=new QHBoxLayout();
    markers->addWidget(Description(QString::fromUtf8("Reducido"),row));
    markers->addStretch();
    markers->addWidget(Description(QString::fromUtf8("Alto"),row));
    detail->addLayout(markers);
    QObject::connect(slider,&QSlider::valueChanged,this,[this,index](int selected){
      const auto& entry=ueopt::kGraphicsEffects[index];
      bool valid=false;
      const double raw=Utf8(tweaks_.graphic_effect_detected[index]).toDouble(&valid);
      const double target=QString::fromLatin1(selected?entry.enabled_value:entry.reduced_value).toDouble();
      tweaks_.graphic_effect_choices[index]=valid && raw==target?-1:selected;
      RefreshEffectLevel(index);
      Changed();
    });
    QObject::connect(reset,&QPushButton::clicked,this,[this,index]{
      tweaks_.graphic_effect_choices[index]=-1;
      RefreshEffectLevel(index);
      Changed();
    });
  } else {
    auto* toggle=new QtSwitch(row);
    toggle->setObjectName(QString::fromLatin1(effect.slug));
    toggle->setChecked(enabled);
    QObject::connect(toggle,&QAbstractButton::toggled,this,[this,index](bool checked){
      tweaks_.graphic_effect_choices[index]=checked?1:0;
      Changed();
    });
    horizontal->addWidget(toggle);
  }
  layout->addWidget(row);
  RefreshEffectLevel(index);
}

void QtGraphicsPanel::RefreshEffectLevel(size_t index) {
  const auto& effect=ueopt::kGraphicsEffects[index];
  const auto slug=QString::fromLatin1(effect.slug);
  auto* slider=controls_root_->findChild<QSlider*>("effect-slider-"+slug);
  if(!slider)return;
  const auto raw=Utf8(tweaks_.graphic_effect_detected[index]);
  const int chosen=tweaks_.graphic_effect_choices[index];
  bool valid=false;
  const double detected=raw.toDouble(&valid);
  const double low=QString::fromLatin1(effect.reduced_value).toDouble();
  const double high=QString::fromLatin1(effect.enabled_value).toDouble();
  const int position=chosen>=0?chosen:valid?
    (std::abs(detected-high)<std::abs(detected-low)?1:0):
    (ueopt::GraphicsEffectIsOn(effect,-1,tweaks_.graphic_effect_detected[index])?1:0);
  const QSignalBlocker block(slider);
  slider->setValue(position);
  if(auto* status=controls_root_->findChild<QLabel*>("effect-status-"+slug))
    status->setText(chosen>=0?QString::fromUtf8("Seleccionado: %1").arg(
      chosen?QString::fromUtf8("Alto"):QString::fromUtf8("Reducido")):
      raw.isEmpty()?QString::fromUtf8("Sin valor detectado"):
      QString::fromUtf8("Detectado: %1%2").arg(raw).arg(
        valid && (detected==low || detected==high)?QString():
        QString::fromUtf8(" (fuera de opciones)")));
  if(auto* reset=controls_root_->findChild<QPushButton*>("effect-reset-"+slug))
    reset->setVisible(chosen>=0);
}

void QtGraphicsPanel::AddFilmGrain(QVBoxLayout* layout) {
  auto* row=new QFrame(this);
  row->setObjectName("settingRow");
  auto* horizontal=new QHBoxLayout(row);
  horizontal->setContentsMargins(4,12,4,12);
  auto* detail=new QVBoxLayout();
  detail->setSpacing(3);
  auto* title=new QLabel(QString::fromUtf8("Grano de película"),row);
  title->setObjectName("settingName");
  title->setToolTip("r.FilmGrain");
  detail->addWidget(title);
  auto* hint=Description(QString::fromUtf8(
    "Añade grano cinematográfico a la imagen. Desactivarlo deja una imagen "
    "más limpia y puede reducir el posprocesamiento."),row);
  hint->setObjectName("film-grain-hint");
  detail->addWidget(hint);
  horizontal->addLayout(detail,1);
  auto* toggle=new QtSwitch(row);
  toggle->setObjectName("film-grain");
  toggle->setChecked(tweaks_.film_grain!=0);
  QObject::connect(toggle,&QAbstractButton::toggled,this,[this](bool checked){
    tweaks_.film_grain=checked?1:0;
    tweaks_.write_film_grain=true;
    Changed();
  });
  horizontal->addWidget(toggle);
  layout->addWidget(row);
}

void QtGraphicsPanel::AddFxaa(QVBoxLayout* layout) {
  auto* row=new QFrame(this);
  row->setObjectName("settingRow");
  auto* box=new QVBoxLayout(row);
  box->setContentsMargins(4,12,4,12);
  box->setSpacing(8);
  auto* title=new QLabel(Translation("graphics.quality.fxaa-quality.name"),row);
  title->setObjectName("settingName");
  title->setToolTip("r.FXAA.Quality");
  auto* intro=new QVBoxLayout();
  intro->setSpacing(3);
  intro->addWidget(title);
  auto* hint=Description(FriendlyHint(
    Translation("graphics.quality.fxaa-quality.hint"),"r.FXAA.Quality"),row);
  hint->setObjectName("fxaa-hint");
  intro->addWidget(hint);
  box->addLayout(intro);
  auto* value=new QLabel(row);
  value->setObjectName("fxaaValue");
  const auto& detected=tweaks_.graphic_quality_detected[ueopt::kFxaaQualityIndex];
  int initial=1;
  if(!detected.empty()) {
    const auto parsed=QString::fromStdString(detected);
    bool valid=false;
    const double number=parsed.toDouble(&valid);
    if(valid && number>=0 && number<=5 && number==int(number))
      initial=int(number);
  }
  value->setText(QString::fromUtf8("Nivel %1").arg(initial));
  box->addWidget(value);
  auto* slider=new QtJumpSlider(Qt::Horizontal,row);
  slider->setObjectName("fxaaSlider");
  slider->setRange(0,5);
  slider->setMinimumHeight(30);
  slider->setValue(initial);
  slider->setSingleStep(1);
  QObject::connect(slider,&QSlider::valueChanged,this,[this,value](int level){
    value->setText(QString::fromUtf8("Nivel %1").arg(level));
    tweaks_.graphic_quality_choices[ueopt::kFxaaQualityIndex]=level;
    Changed();
  });
  box->addWidget(slider);
  layout->addWidget(row);
}

void QtGraphicsPanel::SetChangedCallback(std::function<void(bool)> callback) {
  changed_=std::move(callback);
  Changed();
}

bool QtGraphicsPanel::HasChanges() const {
  return ueopt::HasSelectedGraphicsEffects(tweaks_) || tweaks_.write_film_grain;
}
void QtGraphicsPanel::ClearPending() {
  ueopt::AdvancedTweaks loaded;
  std::error_code ec;
  if(!ini_.empty() && std::filesystem::is_regular_file(ini_,ec) &&
     ueopt::LoadAdvancedTweaks(ini_,loaded)) {
    tweaks_=std::move(loaded);
  } else {
    tweaks_.graphic_effect_choices.fill(-1);
    tweaks_.graphic_quality_choices.fill(-1);
    tweaks_.write_film_grain=false;
  }
  for(const auto& effect:ueopt::kGraphicsEffects) {
    const size_t index=&effect-&ueopt::kGraphicsEffects[0];
    const bool enabled=ueopt::GraphicsEffectIsOn(effect,-1,
                                tweaks_.graphic_effect_detected[index]);
    if(auto* toggle=controls_root_->findChild<QtSwitch*>(QString::fromLatin1(effect.slug))) {
      QSignalBlocker block(toggle);
      toggle->setChecked(enabled);
    }
    RefreshEffectLevel(index);
  }
  if(auto* grain=controls_root_->findChild<QtSwitch*>("film-grain")) {
    QSignalBlocker block(grain);
    grain->setChecked(tweaks_.film_grain!=0);
  }
  for(size_t index=0;index<ueopt::kGraphicsQualityOptions.size();++index) {
    const auto& option=ueopt::kGraphicsQualityOptions[index];
    if(index==ueopt::kFxaaQualityIndex) {
      int chosen=DetectedQualityChoice(option,
        tweaks_.graphic_quality_detected[index]);
      if(chosen<0) chosen=1;
      if(auto* slider=controls_root_->findChild<QSlider*>("fxaaSlider")) {
        QSignalBlocker block(slider);
        slider->setValue(chosen);
      }
      if(auto* value=controls_root_->findChild<QLabel*>("fxaaValue"))
        value->setText(QString::fromUtf8("Nivel %1").arg(chosen));
    } else RefreshQualityChoice(index);
  }
  Changed();
}

void QtGraphicsPanel::Changed() {
  if(changed_) changed_(loaded_ && !ini_.empty() && HasChanges());
}

bool QtGraphicsPanel::Apply(std::string* error) {
  if(!loaded_) {
    if(error) *error=load_error_;
    return false;
  }
  if(ini_.empty()) {
    if(error) *error="No se encontro una ruta Engine.ini del juego.";
    return false;
  }
  if(!HasChanges()) return true;
  if(!ueopt::ApplyAdvancedTweaks(ini_,tweaks_,error)) return false;
  ClearPending();
  return true;
}
