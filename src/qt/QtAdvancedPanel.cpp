#include "QtAdvancedPanel.h"
#include "QtGraphicsPanel.h"
#include "QtSwitch.h"
#include "engine/VideoMemory.h"
#include "ui/TextCatalog.h"
#include <QComboBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSlider>
#include "QtJumpSlider.h"
#include <QVBoxLayout>
#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace {
QLabel* Hint(const QString& text,QWidget* parent) {
  auto* label=new QLabel(text,parent);
  label->setObjectName("hint");
  label->setWordWrap(true);
  return label;
}
void Heading(QVBoxLayout* layout,const char* text) {
  auto* label=new QLabel(QString::fromUtf8(text));
  label->setObjectName("sectionHeading");
  layout->addWidget(label);
}
QString Name(const std::string& key,const QString& fallback) {
  const auto value=ueopt::Strings().Get(key);
  return value.empty()?fallback:QString::fromUtf8(value.c_str());
}
QString MemoryDescription(const QString& key) {
  const std::array<std::pair<const char*,const char*>,5> descriptions{{
    {"r.Streaming.PoolSize",
      "rml.memory_panel.r_streaming_poolsize_limitar_el_pool_puede_reducir_memoria_pero_u"},
    {"r.Streaming.MipBias",
      "rml.memory_panel.r_streaming_mipbias_aumentarlo_puede_ahorrar_vram_a_costa_de_niti"},
    {"grass.DensityScale",
      "rml.memory_panel.grass_densityscale_solo_se_aplica_en_juegos_cuyos_materiales_y_si"},
    {"foliage.DensityScale",
      "rml.memory_panel.foliage_densityscale_complementa_la_escala_de_hierba_y_no_reempla"},
    {"r.AntiAliasingMethod",
      "rml.memory_panel.r_antialiasingmethod_elige_un_metodo_solo_si_el_motor_lo_admite_t"}
  }};
  for(const auto& entry:descriptions)
    if(key==QString::fromLatin1(entry.first)) return Name(entry.second,key);
  for(size_t i=0;i<ueopt::kStreamingExtraKeys.size();++i)
    if(key==QString::fromLatin1(ueopt::kStreamingExtraKeys[i]))
      return Name("streaming.option."+std::to_string(i)+".description",key);
  return key;
}
QString ExplainedHint(const QString& key,const QString& source=QString()) {
  const std::pair<const char*,const char*> descriptions[]={{
    "r.Streaming.MipBias","Reduce la resolución de las texturas que se cargan. 0 es normal; 10 es extremo y puede dejarlas muy borrosas."},{
    "r.VolumetricFog","Dibuja niebla en 3D con luces y sombras. Desactivarla puede mejorar los FPS."},{
    "r.DepthOfFieldQuality","Desenfoca los objetos fuera del plano de enfoque. "
      "Desactivarlo mantiene la imagen más nítida."},{
    "r.LensFlareQuality","Controla los destellos producidos por luces intensas "
      "en la cámara."},{
    "r.LightShaftQuality","Activa los rayos de luz visibles en algunas escenas "
      "y puede aumentar la carga gráfica."},{
    "r.SceneColorFringeQuality","Controla los bordes de color de la imagen. "
      "Desactivarlo elimina la aberración cromática."},{
    "r.ViewDistanceScale","Ajusta a qué distancia se dibujan los objetos. "
      "Reducirla puede hacer desaparecer elementos lejanos. 2% es extremo."},{
    "r.MaxAnisotropy","Hace que el suelo y otras texturas vistas de lado se vean más nítidas."},{
    "r.EmitterSpawnRateScale","Ajusta cuántas partículas se generan en los efectos. "
      "Reducirlas puede simplificar humo, chispas y explosiones."},{
    "r.Shadow.MaxResolution","Limita la resolución de las sombras. "
      "Los valores 32 y 64 pueden degradar mucho las sombras."},{
    "r.Tonemapper.Sharpen","Ajusta la nitidez aplicada durante el posprocesamiento. "
      "Un valor excesivo puede resaltar bordes artificialmente."},{
    "r.VolumetricFog.GridPixelSize","Controla el tamaño de la cuadrícula de niebla. "
      "Valores altos reducen su detalle y pueden mejorar el rendimiento."},{
    "r.Nanite.MaxPixelsPerEdge","Ajusta el detalle de la geometría Nanite "
      "en juegos UE5 compatibles."},{
    "r.ShaderPipelineCache.Enabled","Permite reutilizar datos gráficos preparados para reducir tirones, si el juego lo admite."},{
    "r.ShaderPipelineCache.StartupMode","Prepara datos gráficos en segundo plano en juegos compatibles."},{
    "s.AsyncLoadingTimeLimit","Tiempo por fotograma dedicado a la carga "
      "asíncrona de recursos; valores altos pueden causar pausas."},{
    "r.Streaming.FramesForFullUpdate","Distribuye la actualización de texturas "
      "a lo largo de varios fotogramas."},{
    "r.ShaderPipelineCache.BackgroundBatchSize","Cantidad de datos gráficos que se preparan juntos en segundo plano."},{
    "r.ShaderPipelineCache.BatchSize","Cantidad de datos gráficos que se preparan juntos durante la carga rápida."},{
    "r.ShaderPipelineCache.BatchTime","Tiempo máximo dedicado a preparar datos gráficos en cada lote."}
  };
  for(const auto& entry:descriptions)
    if(key==QString::fromLatin1(entry.first))
      return QString::fromUtf8(entry.second);
  QString description=source.isEmpty()?MemoryDescription(key):source;
  const QString prefix=key+". ";
  if(description.startsWith(prefix,Qt::CaseInsensitive))
    description.remove(0,prefix.size());
  if(description==key || description.trimmed().isEmpty())
    return QString::fromUtf8("Ajustá esta opción solo si el juego la admite.");
  return description.trimmed();
}
QString LoggingLabel(int value) {
  switch(value) {
    case 0: return QString::fromUtf8("Mínimo");
    case 1: return QString::fromUtf8("Solo errores");
    case 2: return QString::fromUtf8("Advertencias");
    default: return QString::fromUtf8("Sin valor detectado");
  }
}
QString DetectedRange(double value,int minimum,int maximum,int step,
                      const QString& suffix) {
  if(value<0) return QString::fromUtf8("Sin valor detectado");
  const bool outside=value<minimum || value>maximum ||
    std::abs(std::remainder(value-minimum,step))>0.00001;
  return QString::fromUtf8("Detectado: %1%2%3").arg(value,0,'f',
    std::floor(value)==value?0:2).arg(suffix).arg(outside?
    QString::fromUtf8(" (fuera de opciones)"):QString());
}
template<size_t N>
std::vector<int> Choices(const std::array<int,N>& values) {
  return {values.begin(),values.end()};
}
int NearestChoiceIndex(const std::vector<int>& values,int detected) {
  int nearest=0;
  for(size_t i=1;i<values.size();++i)
    if(std::abs(static_cast<long long>(values[i])-detected)<
       std::abs(static_cast<long long>(values[size_t(nearest)])-detected))nearest=int(i);
  return nearest;
}
QString DetectedChoice(int detected,const std::vector<int>& values,
                       const QString& suffix) {
  if(detected<0)return QString::fromUtf8("Sin valor detectado");
  const bool supported=std::find(values.begin(),values.end(),detected)!=values.end();
  return QString::fromUtf8("Detectado: %1%2%3").arg(detected).arg(suffix).arg(
    supported?QString():QString::fromUtf8(" (fuera de opciones)"));
}
QVBoxLayout* SectionCard(QVBoxLayout* parent,QWidget* owner,
    const char* id,const char* label,const char* title) {
  auto* card=new QFrame(owner);
  card->setObjectName("card");
  card->setProperty("advancedSection",QString::fromLatin1(id));
  auto* contents=new QVBoxLayout(card);
  contents->setContentsMargins(24,19,24,24);
  contents->setSpacing(8);
  auto* category=new QLabel(QString::fromUtf8(label),card);
  category->setObjectName("cardLabel");
  contents->addWidget(category);
  auto* heading=new QLabel(QString::fromUtf8(title),card);
  heading->setObjectName("previewTitle");
  contents->addWidget(heading);
  parent->addWidget(card);
  return contents;
}
}

void QtAdvancedPanel::AddToggle(QVBoxLayout* layout,const QString& name,
    const QString& hint,bool current,std::function<void(bool)> setter) {
  auto* row=new QFrame(this);
  row->setObjectName("settingRow");
  auto* horizontal=new QHBoxLayout(row);
  horizontal->setContentsMargins(4,12,4,12);
  auto* detail=new QVBoxLayout();
  detail->setSpacing(3);
  auto* title=new QLabel(name,row);
  title->setObjectName("settingName");
  title->setToolTip(hint);
  detail->addWidget(title);
  detail->addWidget(Hint(ExplainedHint(hint),row));
  horizontal->addLayout(detail,1);
  auto* toggle=new QtSwitch(row);
  if(hint=="r.ShaderPipelineCache.Enabled")
    toggle->setObjectName("pso-cache-switch");
  toggle->setChecked(current);
  QObject::connect(toggle,&QAbstractButton::toggled,this,
    [this,setter](bool on){setter(on);changed_();});
  horizontal->addWidget(toggle);
  layout->addWidget(row);
}

QComboBox* QtAdvancedPanel::AddChoice(QVBoxLayout* layout,const QString& name,
    const QString& hint,int current,const std::vector<int>& values,
    std::function<void(int)> setter,const QString& suffix) {
  auto* row=new QFrame(this);
  row->setObjectName("settingRow");
  auto* horizontal=new QHBoxLayout(row);
  horizontal->setContentsMargins(4,12,4,12);
  auto* detail=new QVBoxLayout();
  detail->setSpacing(3);
  auto* title=new QLabel(name,row);
  title->setObjectName("settingName");
  title->setToolTip(hint);
  detail->addWidget(title);
  detail->addWidget(Hint(ExplainedHint(hint),row));
  horizontal->addLayout(detail,1);
  auto* select=new QComboBox(row);
  select->setObjectName(hint);
  select->setMinimumWidth(120);
  int selected=-1;
  for(size_t i=0;i<values.size();++i) {
    select->addItem(values[i]<0?QString::fromUtf8("Sin modificar"):
                    QString::number(values[i])+suffix,values[i]);
    if(values[i]==current) selected=int(i);
  }
  if(selected<0) {
    selected=select->count();
    select->addItem(QString::fromUtf8("Actual: %1%2").arg(current).arg(suffix),current);
  }
  select->setCurrentIndex(selected);
  QObject::connect(select,static_cast<void(QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
    this,[this,select,setter](int index){
      if(index<0) return;
      setter(select->itemData(index).toInt());
      changed_();
    });
  horizontal->addWidget(select);
  layout->addWidget(row);
  return select;
}

void QtAdvancedPanel::AddChoiceButtons(QVBoxLayout* layout,
    const QString& name,const QString& hint,int detected,
    const std::vector<int>& values,std::function<void(int)> setter,
    std::function<void()> keep,const QString& suffix,int suggested,
    const std::vector<QString>& labels) {
  auto* row=new QFrame(this);
  row->setObjectName("settingRow");
  auto* box=new QVBoxLayout(row);
  box->setContentsMargins(4,12,4,12);
  box->setSpacing(7);
  auto* intro=new QVBoxLayout();
  intro->setSpacing(3);
  auto* title=new QLabel(name,row);
  title->setObjectName("settingName");
  title->setToolTip(hint);
  intro->addWidget(title);
  intro->addWidget(Hint(ExplainedHint(hint),row));
  box->addLayout(intro);
  auto* options=new QHBoxLayout();
  options->setSpacing(7);
  const QString prefix="memory-"+hint;
  auto* unchanged=new QPushButton(QString::fromUtf8("Mantener"),row);
  unchanged->setObjectName(prefix+"-keep");
  unchanged->setProperty("memoryChoice",true);
  unchanged->setCheckable(true);
  unchanged->setAutoExclusive(true);
  unchanged->setChecked(true);
  QObject::connect(unchanged,&QPushButton::clicked,this,
    [this,keep]{keep();changed_();});
  options->addWidget(unchanged);
  if(suggested>0) {
    auto* button=new QPushButton(QString::fromUtf8("Sugerido: %1 MB").arg(suggested),row);
    button->setObjectName(prefix+"-suggested");
    button->setProperty("memoryChoice",true);
    button->setCheckable(true);
    button->setAutoExclusive(true);
    QObject::connect(button,&QPushButton::clicked,this,
      [this,setter,suggested]{setter(suggested);changed_();});
    options->addWidget(button);
  }
  for(size_t i=0;i<values.size();++i) {
    const int value=values[i];
    auto* button=new QPushButton(i<labels.size()?labels[i]:
      QString::number(value)+suffix,row);
    button->setObjectName(prefix+"-"+QString::number(value));
    button->setProperty("memoryChoice",true);
    button->setCheckable(true);
    button->setAutoExclusive(true);
    QObject::connect(button,&QPushButton::clicked,this,
      [this,setter,value]{setter(value);changed_();});
    options->addWidget(button);
  }
  options->addStretch();
  box->addLayout(options);
  auto* status=Hint(detected<0?QString::fromUtf8("Sin valor detectado"):
    QString::fromUtf8("Detectado: %1%2").arg(detected).arg(suffix),row);
  status->setObjectName("memory-status-"+hint);
  box->addWidget(status);
  layout->addWidget(row);
}

void QtAdvancedPanel::AddChoiceSlider(QVBoxLayout* layout,
    const QString& name,const QString& key,std::function<int()> detected,
    const std::vector<int>& values,std::function<void(int)> setter,
    std::function<void()> keep,const QString& suffix,int suggested,int fallback) {
  auto* row=new QFrame(this);
  row->setObjectName("settingRow");
  auto* box=new QVBoxLayout(row);
  box->setContentsMargins(4,12,4,12);
  box->setSpacing(8);
  auto* title=new QLabel(name,row);
  title->setObjectName("settingName");
  title->setToolTip(key);
  box->addWidget(title);
  QString description=ExplainedHint(key);
  if(key=="r.Streaming.MipBias") {
    const int keep=description.indexOf("Mantener");
    if(keep>=0)description=description.left(keep)+
      QString::fromUtf8("Solo se modifica al mover el deslizador.");
  }
  box->addWidget(Hint(description,row));
  if(suggested>0)
    box->addWidget(Hint(QString::fromUtf8("Sugerido: %1 MB").arg(suggested),row));
  auto* header=new QHBoxLayout();
  auto* status=Hint(DetectedChoice(detected(),values,suffix),row);
  status->setObjectName("memory-status-"+key);
  header->addWidget(status,1);
  auto* undo=new QPushButton(QString::fromUtf8("Revertir"),row);
  undo->setObjectName("memory-"+key+"-undo");
  undo->setProperty("qualityReset",true);
  undo->hide();
  header->addWidget(undo);
  box->addLayout(header);
  auto* slider=new QtJumpSlider(Qt::Horizontal,row);
  slider->setObjectName("memory-slider-"+key);
  slider->setMinimumHeight(30);
  slider->setRange(0,int(values.size())-1);
  slider->setValue(NearestChoiceIndex(values,detected()<0?fallback:detected()));
  QObject::connect(slider,&QSlider::valueChanged,this,
    [this,detected,values,setter,keep,status,undo,suffix](int index) {
      const int value=values[size_t(index)];
      const bool pending=value!=detected();
      if(pending)setter(value);
      else keep();
      status->setText(pending?
        QString::fromUtf8("Pendiente: %1%2 | %3").arg(value).arg(suffix).arg(
          DetectedChoice(detected(),values,suffix)):
        DetectedChoice(detected(),values,suffix));
      undo->setVisible(pending);
      changed_();
    });
  QObject::connect(undo,&QPushButton::clicked,this,
    [this,slider,detected,values,keep,status,undo,suffix,fallback] {
      keep();
      {
        QSignalBlocker block(slider);
        slider->setValue(NearestChoiceIndex(values,detected()<0?fallback:detected()));
      }
      status->setText(DetectedChoice(detected(),values,suffix));
      undo->hide();
      changed_();
    });
  box->addWidget(slider);
  auto* markers=new QHBoxLayout();
  for(size_t i=0;i<values.size();++i) {
    if(values.size()>11 && i!=0 && i!=values.size()/2 && i+1!=values.size())continue;
    if(i)markers->addStretch();
    markers->addWidget(Hint(QString::number(values[i])+suffix,row));
  }
  box->addLayout(markers);
  layout->addWidget(row);
}

bool QtAdvancedPanel::HasChanges() const {
  const auto& t=tweaks_;
  return t.logging>=0 ||
    t.performance!=original_.performance ||
    t.write_view_distance || t.write_shadow_resolution ||
    t.write_anti_aliasing || t.write_particle_spawn ||
    t.write_volumetric_fog || t.write_depth_of_field ||
    t.write_max_anisotropy || t.write_lens_flare ||
    t.write_light_shafts || t.write_chromatic_aberration ||
    t.write_pso_cache || t.write_pso_startup_mode || t.write_shader_async ||
    t.write_disable_gpu_crash_diagnostics || t.write_parallel_experimental ||
    t.write_async_loading_limit || t.write_texture_update_frames ||
    t.write_pso_background_batch_size || t.write_texture_pool ||
    t.write_texture_mip_bias || t.write_grass_density ||
    t.write_foliage_density || t.write_sharpen ||
    t.write_fog_grid || t.write_nanite_pixels ||
    t.write_pso_batch_size || t.write_pso_batch_time ||
    std::any_of(t.write_streaming_extras.begin(),t.write_streaming_extras.end(),
      [](bool enabled){return enabled;});
}

void QtAdvancedPanel::RefreshShaderAsyncBundle() {
  if(auto* toggle=controls_root_->findChild<QtSwitch*>("pso-cache-switch")) {
    const QSignalBlocker block(toggle);
    toggle->setChecked(tweaks_.write_pso_cache?
      tweaks_.pso_cache_enabled!=0:original_.pso_cache_enabled!=0);
  }
  const auto prefix=QString::fromLatin1("memory-r.ShaderPipelineCache.StartupMode-");
  if(auto* keep=controls_root_->findChild<QPushButton*>(prefix+"keep")) {
    const QSignalBlocker block(keep);
    keep->setChecked(!tweaks_.write_pso_startup_mode);
  }
  if(auto* mode=controls_root_->findChild<QPushButton*>(prefix+"2")) {
    const QSignalBlocker block(mode);
    mode->setChecked(tweaks_.write_pso_startup_mode);
  }
  if(auto* status=controls_root_->findChild<QLabel*>(
      "memory-status-r.ShaderPipelineCache.StartupMode"))
    status->setText(tweaks_.write_pso_startup_mode?
      QString::fromUtf8("Seleccionado: segundo plano (2)"):
      DetectedChoice(original_.pso_startup_mode,{2},QString()));
  if(auto* button=controls_root_->findChild<QPushButton*>("shader-async-bundle")) {
    const QSignalBlocker block(button);
    button->setChecked(shader_async_enabled_);
  }
  if(auto* status=controls_root_->findChild<QLabel*>("shader-async-status"))
    status->setText(shader_async_enabled_?
      QString::fromUtf8("Pendiente: compilación asíncrona, trabajadores y caché PSO."):
      QString::fromUtf8("Sin cambios seleccionados por este botón."));
}

void QtAdvancedPanel::CancelShaderAsyncBundle() {
  if(!shader_async_enabled_)return;
  shader_async_enabled_=false;
  tweaks_.write_shader_async=false;
  tweaks_.pso_cache_enabled=shader_async_before_.pso_cache_enabled;
  tweaks_.write_pso_cache=shader_async_before_.write_pso_cache;
  tweaks_.pso_startup_mode=shader_async_before_.pso_startup_mode;
  tweaks_.write_pso_startup_mode=shader_async_before_.write_pso_startup_mode;
  RefreshShaderAsyncBundle();
}

void QtAdvancedPanel::RefreshGpuCrashDiagnostics() {
  if(auto* button=controls_root_->findChild<QPushButton*>("gpu-crash-disable")) {
    const QSignalBlocker block(button);
    button->setChecked(tweaks_.write_disable_gpu_crash_diagnostics);
  }
  if(auto* status=controls_root_->findChild<QLabel*>("gpu-crash-status")) {
    if(tweaks_.write_disable_gpu_crash_diagnostics) {
      status->setText(QString::fromUtf8(
        "Pendiente: desactivar los 7 diagnósticos al pulsar Aplicar."));
    } else {
      const auto& values=original_.gpu_crash_diagnostics;
      const int detected=int(std::count_if(values.begin(),values.end(),
        [](int value){return value>=0;}));
      const int disabled=int(std::count(values.begin(),values.end(),0));
      status->setText(QString::fromUtf8(
        "Detectados: %1 de 7; desactivados: %2. Sin cambios pendientes.")
        .arg(detected).arg(disabled));
    }
  }
}

void QtAdvancedPanel::RefreshParallelExperimental() {
  if(auto* button=controls_root_->findChild<QPushButton*>("parallel-experimental")) {
    const QSignalBlocker block(button);
    button->setChecked(tweaks_.write_parallel_experimental);
  }
  if(auto* status=controls_root_->findChild<QLabel*>("parallel-experimental-status")) {
    if(tweaks_.write_parallel_experimental) {
      status->setText(QString::fromUtf8(
        "Pendiente: %1 opciones paralelas con valor 1, al pulsar Aplicar.")
        .arg(ueopt::kParallelExperimentalCount));
    } else {
      const auto& values=original_.parallel_detected;
      const int detected=int(std::count_if(values.begin(),values.end(),
        [](int value){return value>=0;}));
      const int enabled=int(std::count(values.begin(),values.end(),1));
      status->setText(QString::fromUtf8(
        "Detectadas: %1 de %2; con valor 1: %3. Sin cambios pendientes.")
        .arg(detected).arg(ueopt::kParallelExperimentalCount).arg(enabled));
    }
  }
}

void QtAdvancedPanel::SyncAfterApply() {
  original_=tweaks_;
  shader_async_enabled_=false;
  tweaks_.logging=-1;
    if(auto* keep=controls_root_->findChild<QPushButton*>("logging-keep"))
    keep->setChecked(true);
  if(auto* status=controls_root_->findChild<QLabel*>("logging-status"))
    status->setText(original_.logging<0?QString::fromUtf8("Sin valor detectado"):
      QString::fromUtf8("Detectado: %1").arg(LoggingLabel(original_.logging)));
  const auto reset=[this](const QString& key,int current,const QString& suffix,
                          const std::vector<int>& values=std::vector<int>{},int fallback=-1) {
    if(auto* button=controls_root_->findChild<QPushButton*>("memory-"+key+"-keep"))
      button->setChecked(true);
    if(auto* slider=controls_root_->findChild<QSlider*>("memory-slider-"+key)) {
      QSignalBlocker block(slider);
      slider->setValue(NearestChoiceIndex(values,current<0?fallback:current));
      if(auto* undo=controls_root_->findChild<QPushButton*>("memory-"+key+"-undo"))
        undo->hide();
    }
    if(auto* status=controls_root_->findChild<QLabel*>("memory-status-"+key))
      status->setText(values.empty()?
        (current<0?QString::fromUtf8("Sin valor detectado"):
          QString::fromUtf8("Detectado: %1%2").arg(current).arg(suffix)):
        DetectedChoice(current,values,suffix));
  };
  reset("r.Streaming.PoolSize",original_.texture_pool_mb," MB",{256,512,1024,2048,4096});
  reset("r.Streaming.MipBias",original_.texture_mip_bias,QString(),{0,1,2,3,4,5,6,7,8,9,10});
  reset("grass.DensityScale",original_.grass_density_percent,"%",{0,50,75,100});
  reset("foliage.DensityScale",original_.foliage_density_percent,"%",Choices(ueopt::kFoliageDensityChoices));
  reset("r.ViewDistanceScale",original_.view_distance_percent,"%",Choices(ueopt::kViewDistanceChoices),100);
  reset("r.Shadow.MaxResolution",original_.shadow_resolution," px",Choices(ueopt::kShadowResolutionChoices),512);
  reset("r.MaxAnisotropy",original_.max_anisotropy,"x",{1,2,4,8,16},4);
  reset("r.VolumetricFog.GridPixelSize",original_.fog_grid_pixel_size," px",{8,16,32,64},32);
  reset("r.AntiAliasingMethod",original_.anti_aliasing_method,QString());
  reset("r.ShaderPipelineCache.StartupMode",original_.pso_startup_mode,QString());
  for(size_t i=0;i<ueopt::kStreamingExtraKeys.size();++i)
    reset(ueopt::kStreamingExtraKeys[i],original_.streaming_extras[i],QString());
  const auto sync_range=[this](const QString& key,double detected,
      int minimum,int maximum,int step,const QString& suffix) {
    if(auto* keep=controls_root_->findChild<QPushButton*>("pso-keep-"+key))
      keep->setChecked(true);
    if(auto* status=controls_root_->findChild<QLabel*>("pso-status-"+key))
      status->setText(DetectedRange(detected,minimum,maximum,step,suffix));
    if(auto* slider=controls_root_->findChild<QSlider*>("pso-slider-"+key)) {
      QSignalBlocker block(slider);
      const int current=detected<0?minimum:int(detected);
      slider->setValue((std::max(minimum,std::min(maximum,current))-minimum)/step);
    }
  };
  sync_range("s.AsyncLoadingTimeLimit",original_.async_loading_limit_ms,1,10,1," ms");
  sync_range("r.Streaming.FramesForFullUpdate",original_.texture_update_frames,1,15,1,
    QString::fromUtf8(" fotogramas"));
  sync_range("r.ShaderPipelineCache.BackgroundBatchSize",
    original_.pso_background_batch_size,1,32,1," PSO");
  sync_range("r.ShaderPipelineCache.BatchSize",original_.pso_batch_size,1,64,1," PSO");
  sync_range("r.ShaderPipelineCache.BatchTime",original_.pso_batch_time_ms,1,32,1," ms");
  RefreshShaderAsyncBundle();
  RefreshGpuCrashDiagnostics();
  RefreshParallelExperimental();
}

void QtAdvancedPanel::AddLoggingChoices(QVBoxLayout* layout) {
  auto* row=new QFrame(this);
  row->setObjectName("settingRow");
  auto* box=new QVBoxLayout(row);
  box->setContentsMargins(4,12,4,12);
  box->setSpacing(8);
  Heading(box,"Mensajes de registro (Core.Log)");
  box->addWidget(Hint(Name(
    "rml.advanced_tweaks_panel.opciones_verificadas_de_unreal_engine_mantener_conserva_la_clave",
    QString::fromUtf8("Mantener no modifica el valor del INI.")),row));
  auto* buttons=new QHBoxLayout();
  const std::array<std::pair<const char*,int>,4> options{{
    {"Mantener",-1},{"Advertencias",2},{"Solo errores",1},{"Mínimo",0}
  }};
  for(const auto& option:options) {
    auto* button=new QPushButton(QString::fromUtf8(option.first),row);
    button->setObjectName(option.second<0?"logging-keep":
      "logging-"+QString::number(option.second));
    button->setProperty("memoryChoice",true);
    button->setCheckable(true);
    button->setAutoExclusive(true);
    button->setChecked(option.second<0);
    QObject::connect(button,&QPushButton::clicked,this,[this,option]{
      tweaks_.logging=option.second;
      changed_();
    });
    buttons->addWidget(button);
  }
  buttons->addStretch();
  box->addLayout(buttons);
  auto* status=Hint(original_.logging<0?QString::fromUtf8("Sin valor detectado"):
    QString::fromUtf8("Detectado: %1").arg(LoggingLabel(original_.logging)),row);
  status->setObjectName("logging-status");
  box->addWidget(status);
  box->addWidget(Hint(Name(
    "rml.advanced_tweaks_panel.minimo_establece_global_none_no_puede_eliminar_mensajes_fatales_r",
    QString::fromUtf8("El modo mínimo puede dificultar el diagnóstico.")),row));
  layout->addWidget(row);
}

void QtAdvancedPanel::AddRangeKeep(QVBoxLayout* layout,const QString& name,
    const QString& key,std::function<double()> detected,int minimum,int maximum,int step,
    std::function<void(int)> setter,std::function<void()> keep,
    const QString& suffix,const QString& hint) {
  auto* row=new QFrame(this);
  row->setObjectName("settingRow");
  auto* box=new QVBoxLayout(row);
  box->setContentsMargins(4,12,4,12);
  box->setSpacing(8);
  auto* title=new QLabel(name,row);
  title->setObjectName("settingName");
  title->setToolTip(key);
  box->addWidget(title);
  box->addWidget(Hint(ExplainedHint(key,hint),row));
  auto* header=new QHBoxLayout();
  auto* status=new QLabel(DetectedRange(detected(),minimum,maximum,step,suffix),row);
  status->setObjectName("pso-status-"+key);
  header->addWidget(status,1);
  auto* unchanged=new QPushButton(QString::fromUtf8("Conservar"),row);
  unchanged->setObjectName("pso-keep-"+key);
  unchanged->setProperty("qualityReset",true);
  unchanged->setCheckable(true);
  unchanged->setChecked(true);
  header->addWidget(unchanged);
  box->addLayout(header);
  auto* slider=new QtJumpSlider(Qt::Horizontal,row);
  slider->setObjectName("pso-slider-"+key);
  slider->setRange(0,(maximum-minimum)/step);
  const int initial=detected()<0?minimum:int(detected());
  slider->setValue((std::max(minimum,std::min(maximum,initial))-minimum)/step);
  QObject::connect(slider,&QSlider::valueChanged,this,
    [this,minimum,step,slider,status,unchanged,setter,suffix](int index){
      const int selected=minimum+index*step;
      unchanged->setChecked(false);
      status->setText(QString::fromUtf8("Seleccionado: %1%2").arg(selected).arg(suffix));
      setter(selected);
      changed_();
    });
  QObject::connect(unchanged,&QPushButton::clicked,this,
    [this,slider,detected,minimum,maximum,step,status,suffix,keep,unchanged] {
      keep();
      unchanged->setChecked(true);
      {
        QSignalBlocker block(slider);
        const int initial=detected()<0?minimum:int(detected());
        slider->setValue((std::max(minimum,std::min(maximum,initial))-minimum)/step);
      }
      status->setText(DetectedRange(detected(),minimum,maximum,step,suffix));
      changed_();
    });
  box->addWidget(slider);
  auto* markers=new QHBoxLayout();
  markers->addWidget(Hint(QString::number(minimum)+suffix,row));
  markers->addStretch();
  markers->addWidget(Hint(QString::number((minimum+maximum)/2)+suffix,row));
  markers->addStretch();
  markers->addWidget(Hint(QString::number(maximum)+suffix,row));
  box->addLayout(markers);
  layout->addWidget(row);
}

void QtAdvancedPanel::AddRange(QVBoxLayout* layout,const QString& name,
    const QString& hint,int current,int minimum,int maximum,int step,
    std::function<void(int)> setter) {
  auto* row=new QFrame(this);
  row->setObjectName("settingRow");
  auto* box=new QVBoxLayout(row);
  box->setContentsMargins(4,12,4,12);
  auto* header=new QHBoxLayout();
  auto* title=new QLabel(name,row);
  title->setObjectName("settingName");
  title->setToolTip(hint);
  header->addWidget(title,1);
  auto* value=new QLabel(QString::number(current),row);
  value->setObjectName("sliderValue");
  if(current<minimum || current>maximum || (current-minimum)%step!=0)
    value->setText(QString::fromUtf8("Actual: %1 (fuera de opciones)").arg(current));
  header->addWidget(value);
  box->addLayout(header);
  box->addWidget(Hint(ExplainedHint(hint),row));
  auto* slider=new QtJumpSlider(Qt::Horizontal,row);
  slider->setObjectName(hint);
  slider->setMinimum(0);
  slider->setMaximum((maximum-minimum)/step);
  slider->setValue((std::max(minimum,std::min(maximum,current))-minimum)/step);
  QObject::connect(slider,&QSlider::valueChanged,this,
    [this,value,setter,minimum,step](int index){
      const int selected=minimum+index*step;
      value->setText(QString::number(selected));
      setter(selected);
      changed_();
    });
  box->addWidget(slider);
  layout->addWidget(row);
}

QtAdvancedPanel::QtAdvancedPanel(ueopt::AdvancedTweaks& tweaks,
    ueopt::UnrealGeneration generation,std::function<void()> changed,QWidget* parent,
    const QtGraphicsSections* sections)
  :QWidget(parent),tweaks_(tweaks),original_(tweaks),generation_(generation),
   changed_(std::move(changed)) {
  if(sections)controls_root_=parent;
  tweaks_.logging=-1;
  auto* layout=new QVBoxLayout(this);
  layout->setContentsMargins(0,0,0,0);
  layout->setSpacing(14);
  auto* effects=sections?sections->effects:SectionCard(layout,this,"effects",
    "Opciones gráficas","Efectos y calidad adicional");
  auto* detail=sections?sections->detail:SectionCard(layout,this,"quality",
    "Opciones gráficas","Distancias y calidad");
  auto* shadows=sections?sections->shadows:detail;
  auto* fog=sections?sections->fog:effects;
  auto* memory=SectionCard(layout,this,"memory",
    "Memoria y calidad","Streaming y vegetación");
  memory_layout_=memory;
  auto* pso=SectionCard(layout,this,"extras",
    "Ajustes opcionales","Carga asíncrona y caché PSO");
  auto* logging=SectionCard(layout,this,"logging",
    "Ajustes adicionales","Registro y rendimiento del motor");
  logging->addWidget(Hint(QString::fromUtf8(
    "Elegí qué mensajes conservar en el registro del motor. "
    "Los ajustes de rendimiento están agrupados arriba en Opciones gráficas."),this));
  auto* crash_row=new QFrame(this);
  crash_row->setObjectName("settingRow");
  auto* crash_layout=new QVBoxLayout(crash_row);
  crash_layout->setContentsMargins(4,12,4,12);
  crash_layout->setSpacing(7);
  auto* crash_button=new QPushButton(
    QString::fromUtf8("Desactivar diagnóstico de fallos de GPU"),crash_row);
  crash_button->setObjectName("gpu-crash-disable");
  crash_button->setCheckable(true);
  crash_button->setProperty("memoryChoice",true);
  crash_button->setToolTip(QString::fromLatin1(
    "r.GPUCrash.Collectionenable, r.GPUCrash.DataDepth, "
    "r.GPUCrashDebugging.Aftermath.Callstack, "
    "r.GPUCrashDebugging.Aftermath.Enabled, "
    "r.GPUCrashDebugging.Aftermath.Markers, "
    "r.GPUCrashDebugging, r.GPUCrashDump"));
  crash_layout->addWidget(crash_button);
  crash_layout->addWidget(Hint(QString::fromUtf8(
    "Pone en 0 las siete opciones de captura y depuración de fallos de GPU. "
    "No impide los cierres ni garantiza más FPS. Desactivarlas puede dificultar "
    "el diagnóstico de errores gráficos; algunos juegos pueden ignorarlas."),
    crash_row));
  auto* crash_status=Hint(QString(),crash_row);
  crash_status->setObjectName("gpu-crash-status");
  crash_layout->addWidget(crash_status);
  logging->addWidget(crash_row);
  QObject::connect(crash_button,&QPushButton::toggled,this,[this](bool disable){
    tweaks_.write_disable_gpu_crash_diagnostics=disable;
    RefreshGpuCrashDiagnostics();
    changed_();
  });
  pso->addWidget(Hint(Name(
    "rml.extras_panel.anti_stuttering_y_carga_de_recursos_son_ajustes_experimentales_pu",
    QString::fromUtf8("Estos ajustes opcionales pueden no tener efecto en todos los juegos.")),
    this));
  auto* async_row=new QFrame(this);
  async_row->setObjectName("settingRow");
  auto* async_layout=new QVBoxLayout(async_row);
  async_layout->setContentsMargins(4,12,4,12);
  async_layout->setSpacing(7);
  auto* async_button=new QPushButton(QString::fromUtf8("Compilación ASYNC de shaders"),async_row);
  async_button->setObjectName("shader-async-bundle");
  async_button->setCheckable(true);
  async_button->setProperty("memoryChoice",true);
  async_button->setToolTip(QString::fromLatin1(
    "r.AsyncPipelineCompile, r.ShaderPipelineCache.Enabled, "
    "r.ShaderPipelineCache.StartupMode, bAllowAsynchronousShaderCompiling, "
    "bAllowCompilingThroughWorkers"));
  async_layout->addWidget(async_button);
  async_layout->addWidget(Hint(QString::fromUtf8(
    "Activa de una vez la compilación asíncrona de shaders, el trabajo en "
    "segundo plano y la caché PSO, si el juego los admite. Puede no tener "
    "efecto en juegos ya compilados; no garantiza más FPS."),async_row));
  auto* async_status=Hint(QString(),async_row);
  async_status->setObjectName("shader-async-status");
  async_layout->addWidget(async_status);
  pso->addWidget(async_row);
  QObject::connect(async_button,&QPushButton::toggled,this,[this](bool enabled){
    if(enabled) {
      shader_async_before_=tweaks_;
      shader_async_enabled_=true;
      tweaks_.write_shader_async=true;
      tweaks_.pso_cache_enabled=1;
      tweaks_.write_pso_cache=true;
      tweaks_.pso_startup_mode=2;
      tweaks_.write_pso_startup_mode=true;
      RefreshShaderAsyncBundle();
    } else CancelShaderAsyncBundle();
    changed_();
  });
  auto* parallel_row=new QFrame(this);
  parallel_row->setObjectName("settingRow");
  auto* parallel_layout=new QVBoxLayout(parallel_row);
  parallel_layout->setContentsMargins(4,12,4,12);
  parallel_layout->setSpacing(7);
  auto* parallel_button=new QPushButton(
    QString::fromUtf8("Procesamiento paralelo (experimental)"),parallel_row);
  parallel_button->setObjectName("parallel-experimental");
  parallel_button->setCheckable(true);
  parallel_button->setProperty("memoryChoice",true);
  parallel_layout->addWidget(parallel_button);
  parallel_layout->addWidget(Hint(QString::fromUtf8(
    "Prepara las %1 opciones Parallel de animación, renderizado, físicas y "
    "otras tareas con valor 1. Muchas no son variables estándar o pueden no "
    "existir en este juego. No obliga al motor a utilizar más núcleos; puede "
    "no cambiar el rendimiento e incluso provocar inestabilidad.")
    .arg(ueopt::kParallelExperimentalCount),parallel_row));
  auto* parallel_status=Hint(QString(),parallel_row);
  parallel_status->setObjectName("parallel-experimental-status");
  parallel_layout->addWidget(parallel_status);
  pso->addWidget(parallel_row);
  QObject::connect(parallel_button,&QPushButton::toggled,this,[this](bool on){
    tweaks_.write_parallel_experimental=on;
    RefreshParallelExperimental();
    changed_();
  });

  AddToggle(fog,QString::fromUtf8("Niebla volumétrica"),"r.VolumetricFog",
    tweaks_.volumetric_fog!=0,[this](bool on){
      tweaks_.volumetric_fog=on?1:0;tweaks_.write_volumetric_fog=true;
    });
  AddToggle(effects,QString::fromUtf8("Profundidad de campo"),"r.DepthOfFieldQuality",
    tweaks_.depth_of_field_quality!=0,[this](bool on){
      tweaks_.depth_of_field_quality=on?1:0;tweaks_.write_depth_of_field=true;
    });
  AddToggle(effects,QString::fromUtf8("Destellos de lente"),"r.LensFlareQuality",
    tweaks_.lens_flare_quality!=0,[this](bool on){
      tweaks_.lens_flare_quality=on?1:0;tweaks_.write_lens_flare=true;
    });
  AddToggle(effects,QString::fromUtf8("Rayos de luz"),"r.LightShaftQuality",
    tweaks_.light_shaft_quality!=0,[this](bool on){
      tweaks_.light_shaft_quality=on?1:0;tweaks_.write_light_shafts=true;
    });
  AddToggle(effects,QString::fromUtf8("Aberración cromática"),"r.SceneColorFringeQuality",
    tweaks_.chromatic_aberration_quality!=0,[this](bool on){
      tweaks_.chromatic_aberration_quality=on?1:0;
      tweaks_.write_chromatic_aberration=true;
    });

  AddChoiceSlider(detail,QString::fromUtf8("Distancia de visión"),"r.ViewDistanceScale",
    [this]{return original_.view_distance_percent;},Choices(ueopt::kViewDistanceChoices),
    [this](int value){tweaks_.view_distance_percent=value;tweaks_.write_view_distance=true;},
    [this]{tweaks_.view_distance_percent=original_.view_distance_percent;tweaks_.write_view_distance=false;},"%",-1,100);
  AddChoiceSlider(detail,QString::fromUtf8("Filtrado anisotrópico"),"r.MaxAnisotropy",
    [this]{return original_.max_anisotropy;},{1,2,4,8,16},
    [this](int value){tweaks_.max_anisotropy=value;tweaks_.write_max_anisotropy=true;},
    [this]{tweaks_.max_anisotropy=original_.max_anisotropy;tweaks_.write_max_anisotropy=false;},"x",-1,4);
  AddRange(detail,QString::fromUtf8("Cantidad de partículas"),
    "r.EmitterSpawnRateScale",tweaks_.particle_spawn_percent<0?100:
      tweaks_.particle_spawn_percent,0,100,5,
    [this](int value){tweaks_.particle_spawn_percent=value;
      tweaks_.write_particle_spawn=true;});
  AddChoiceSlider(shadows,QString::fromUtf8("Resolución de sombras"),
    "r.Shadow.MaxResolution",[this]{return original_.shadow_resolution;},
    Choices(ueopt::kShadowResolutionChoices),
    [this](int value){tweaks_.shadow_resolution=value;tweaks_.write_shadow_resolution=true;},
    [this]{tweaks_.shadow_resolution=original_.shadow_resolution;tweaks_.write_shadow_resolution=false;}," px",-1,512);
  AddRange(detail,QString::fromUtf8("Nitidez"),"r.Tonemapper.Sharpen",
    std::max(0,tweaks_.sharpen_tenths),0,20,1,
    [this](int value){tweaks_.sharpen_tenths=value;tweaks_.write_sharpen=true;});
  AddChoiceSlider(fog,QString::fromUtf8("Cuadrícula de niebla"),
    "r.VolumetricFog.GridPixelSize",
    [this]{return original_.fog_grid_pixel_size;},
    {8,16,32,64},[this](int value){tweaks_.fog_grid_pixel_size=value;
      tweaks_.write_fog_grid=true;},
    [this]{tweaks_.fog_grid_pixel_size=original_.fog_grid_pixel_size;tweaks_.write_fog_grid=false;}," px",-1,32);
  if(generation_==ueopt::UnrealGeneration::UE5)
    AddRange(detail,QString::fromUtf8("Tamaño de triángulos Nanite (×10)"),
      "r.Nanite.MaxPixelsPerEdge",tweaks_.nanite_pixels_per_edge_tenths<0?10:
        tweaks_.nanite_pixels_per_edge_tenths,5,40,5,
      [this](int value){tweaks_.nanite_pixels_per_edge_tenths=value;
        tweaks_.write_nanite_pixels=true;});

  const int dedicated_vram=ueopt::QueryDedicatedVramMb();
  const int suggested_pool=ueopt::SuggestTexturePool(dedicated_vram);
  memory->addWidget(Hint(dedicated_vram>0?
    QString::fromUtf8("VRAM dedicada detectada: %1 MB.").arg(dedicated_vram):
    QString::fromUtf8("No se detectó VRAM dedicada mediante DXGI."),this));
  AddChoiceSlider(memory,QString::fromUtf8("Pool de texturas"),
    "r.Streaming.PoolSize",[this]{return original_.texture_pool_mb;},
    {256,512,1024,2048,4096},
    [this](int value){tweaks_.texture_pool_mb=value;
      tweaks_.write_texture_pool=true;},
    [this]{tweaks_.texture_pool_mb=original_.texture_pool_mb;
      tweaks_.write_texture_pool=false;}," MB",suggested_pool);
  AddChoiceSlider(memory,QString::fromUtf8("Reducción de detalle de texturas (MipBias)"),
    "r.Streaming.MipBias",[this]{return original_.texture_mip_bias;},{0,1,2,3,4,5,6,7,8,9,10},
    [this](int value){tweaks_.texture_mip_bias=value;
      tweaks_.write_texture_mip_bias=true;},
    [this]{tweaks_.texture_mip_bias=original_.texture_mip_bias;
      tweaks_.write_texture_mip_bias=false;});
  AddChoiceSlider(memory,QString::fromUtf8("Densidad de hierba"),
    "grass.DensityScale",[this]{return original_.grass_density_percent;},{0,50,75,100},
    [this](int value){tweaks_.grass_density_percent=value;
      tweaks_.write_grass_density=true;},
    [this]{tweaks_.grass_density_percent=original_.grass_density_percent;
      tweaks_.write_grass_density=false;},"%");
  AddChoiceSlider(memory,QString::fromUtf8("Densidad de vegetación"),
    "foliage.DensityScale",[this]{return original_.foliage_density_percent;},Choices(ueopt::kFoliageDensityChoices),
    [this](int value){tweaks_.foliage_density_percent=value;
      tweaks_.write_foliage_density=true;},
    [this]{tweaks_.foliage_density_percent=original_.foliage_density_percent;
      tweaks_.write_foliage_density=false;},"%");
  AddChoiceButtons(sections?sections->antialiasing:memory,
    QString::fromUtf8("Método de antialiasing"),
    "r.AntiAliasingMethod",tweaks_.anti_aliasing_method,
    generation_==ueopt::UnrealGeneration::UE5?
      std::vector<int>{0,1,2,4}:std::vector<int>{0,1,2},
    [this](int value){tweaks_.anti_aliasing_method=value;
      tweaks_.write_anti_aliasing=true;},
    [this]{tweaks_.anti_aliasing_method=original_.anti_aliasing_method;
      tweaks_.write_anti_aliasing=false;},
    QString(),-1,generation_==ueopt::UnrealGeneration::UE5?
      std::vector<QString>{QString::fromUtf8("Desactivado"),"FXAA","TAA",
        QString::fromUtf8("TSR (UE5)")}:
      std::vector<QString>{QString::fromUtf8("Desactivado"),"FXAA","TAA"});
  AddToggle(pso,QString::fromUtf8("Caché de shaders PSO"),
    "r.ShaderPipelineCache.Enabled",tweaks_.pso_cache_enabled!=0,
    [this](bool on){CancelShaderAsyncBundle();
      tweaks_.pso_cache_enabled=on?1:0;tweaks_.write_pso_cache=true;
      RefreshShaderAsyncBundle();});
  AddChoiceButtons(pso,QString::fromUtf8("Compilación PSO en segundo plano"),
    "r.ShaderPipelineCache.StartupMode",original_.pso_startup_mode,{2},
    [this](int value){CancelShaderAsyncBundle();tweaks_.pso_startup_mode=value;
      tweaks_.write_pso_startup_mode=true;RefreshShaderAsyncBundle();},
    [this]{CancelShaderAsyncBundle();tweaks_.pso_startup_mode=original_.pso_startup_mode;
      tweaks_.write_pso_startup_mode=false;RefreshShaderAsyncBundle();},
    QString(),-1,{QString::fromUtf8("Segundo plano (2)")});
  AddRangeKeep(pso,QString::fromUtf8("Tiempo de carga asíncrona"),
    "s.AsyncLoadingTimeLimit",[this]{return original_.async_loading_limit_ms;},1,10,1,
    [this](int value){tweaks_.async_loading_limit_ms=value;
      tweaks_.write_async_loading_limit=true;},
    [this]{tweaks_.async_loading_limit_ms=original_.async_loading_limit_ms;
      tweaks_.write_async_loading_limit=false;}," ms",
    Name("rml.extras_panel.s_asyncloadingtimelimit_tiempo_aproximado_por_fotograma_para_carg",
         "s.AsyncLoadingTimeLimit"));
  AddRangeKeep(pso,QString::fromUtf8("Fotogramas de actualización de texturas"),
    "r.Streaming.FramesForFullUpdate",
    [this]{return original_.texture_update_frames;},1,15,1,
    [this](int value){tweaks_.texture_update_frames=value;
      tweaks_.write_texture_update_frames=true;},
    [this]{tweaks_.texture_update_frames=original_.texture_update_frames;
      tweaks_.write_texture_update_frames=false;},
    QString::fromUtf8(" fotogramas"),
    Name("rml.extras_panel.r_streaming_framesforfullupdate_reparte_el_trabajo_del_streaming",
      "r.Streaming.FramesForFullUpdate"));
  AddRangeKeep(pso,QString::fromUtf8("PSO por lote en segundo plano"),
    "r.ShaderPipelineCache.BackgroundBatchSize",
    [this]{return original_.pso_background_batch_size;},1,32,1,
    [this](int value){tweaks_.pso_background_batch_size=value;
      tweaks_.write_pso_background_batch_size=true;},
    [this]{tweaks_.pso_background_batch_size=original_.pso_background_batch_size;
      tweaks_.write_pso_background_batch_size=false;}," PSO",
    Name("rml.extras_panel.r_shaderpipelinecache_backgroundbatchsize_cuantos_estados_grafico",
      "r.ShaderPipelineCache.BackgroundBatchSize"));
  AddRangeKeep(pso,QString::fromUtf8("PSO por lote rápido"),
    "r.ShaderPipelineCache.BatchSize",
    [this]{return original_.pso_batch_size;},1,64,1,
    [this](int value){tweaks_.pso_batch_size=value;
      tweaks_.write_pso_batch_size=true;},
    [this]{tweaks_.pso_batch_size=original_.pso_batch_size;
      tweaks_.write_pso_batch_size=false;}," PSO",
    Name("modern.extras.pso_batch_size_hint","r.ShaderPipelineCache.BatchSize"));
  AddRangeKeep(pso,QString::fromUtf8("Presupuesto de lote PSO"),
    "r.ShaderPipelineCache.BatchTime",
    [this]{return original_.pso_batch_time_ms;},1,32,1,
    [this](int value){tweaks_.pso_batch_time_ms=value;
      tweaks_.write_pso_batch_time=true;},
    [this]{tweaks_.pso_batch_time_ms=original_.pso_batch_time_ms;
      tweaks_.write_pso_batch_time=false;}," ms",
    Name("modern.extras.pso_batch_time_hint","r.ShaderPipelineCache.BatchTime"));
  Heading(pso,"Streaming de texturas (UE4/UE5)");
  pso->addWidget(Hint(Name("streaming.section_description",
    QString::fromUtf8("Controles opcionales del streaming; Conservar no modifica el INI.")),
    this));
  for(size_t i=0;i<ueopt::kStreamingExtraKeys.size();++i) {
    const auto index=i;
    const QString key=QString::fromLatin1(ueopt::kStreamingExtraKeys[i]);
    AddChoiceButtons(pso,Name("streaming.option."+std::to_string(i)+".name",key),
      key,original_.streaming_extras[i],{0,1},
      [this,index](int value){tweaks_.streaming_extras[index]=value;
        tweaks_.write_streaming_extras[index]=true;},
      [this,index]{tweaks_.streaming_extras[index]=original_.streaming_extras[index];
        tweaks_.write_streaming_extras[index]=false;},
      QString(),-1,{QString::fromUtf8("Desactivar (0)"),
                    QString::fromUtf8("Activar (1)")});
  }

  AddLoggingChoices(logging);
  RefreshShaderAsyncBundle();
  RefreshGpuCrashDiagnostics();
  RefreshParallelExperimental();
  layout->addStretch();
}
