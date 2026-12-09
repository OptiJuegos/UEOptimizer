#include "../QtModernPage.h"
#include "../QtUE3Page.h"
#include "../QtGraphicsPanel.h"
#include "../QtSwitch.h"
#include "game/GameConfigDiscovery.h"
#include "../QtJumpSlider.h"
#include "settings/modern/GraphicsEffects.h"
#include "ui/TextCatalog.h"
#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QFontInfo>
#include <QFrame>
#include <QLabel>
#include <QLayout>
#include <QMessageBox>
#include <QPixmap>
#include <QPushButton>
#include <QRegularExpression>
#include <QSlider>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QTextEdit>
#include <iostream>

namespace {
bool Check(bool condition,const char* message) {
  if(!condition) std::cerr<<"Qt UI smoke FAIL: "<<message<<"\n";
  return condition;
}
bool Write(const QString& path,const QByteArray& data) {
  QFile file(path);
  return file.open(QIODevice::WriteOnly) && file.write(data)==data.size();
}
QByteArray Read(const QString& path) {
  QFile file(path);
  if(!file.open(QIODevice::ReadOnly)) return {};
  return file.readAll();
}
bool ModernInFolder(const QString& platform,bool manual) {
  QTemporaryDir directory;
  if(!Check(directory.isValid(),"modern temporary directory")) return false;
  const QString config=directory.path()+"/Saved/Config/"+platform;
  if(!Check(QDir().mkpath(config),"modern config directory")) return false;
  const QString engine=config+"/Engine.ini";
  const QString game=config+"/GameUserSettings.ini";
  const QByteArray engine_original("[SystemSettings]\r\n"
                                   "r.BloomQuality=1\r\nUnrelated=Keep\r\n");
  const QByteArray game_original("[/Script/Engine.GameUserSettings]\n"
                                 "ResolutionSizeX=1920\nResolutionSizeY=1080\n"
                                 "FullscreenMode=1\nFrameRateLimit=60.0\n"
                                 "[ScalabilityGroups]\nsg.ShadowQuality=2\n");
  if(!Check(Write(engine,engine_original) && Write(game,game_original),
            "modern input files")) return false;
  ueopt::ScanResult scan;
  scan.engine.generation=ueopt::UnrealGeneration::UE4;
  ueopt::Config entry;
  entry.path=std::filesystem::path(engine.toStdWString());
  entry.source="LocalAppData";
  entry.category="Engine.ini";
  if(manual) {
    std::set<std::filesystem::path> seen;
    ueopt::game_scan::InspectManualFolder(
      std::filesystem::path(config.toStdWString()),seen,scan.configs);
    if(!Check(scan.configs.size()==2,"Manual PC scan finds both INIs"))return false;
  } else scan.configs.push_back(entry);
  QtModernPage page(scan);
  if(!Check(!page.HasChanges(),"modern initial state is read-only")) return false;
  if(!qgetenv("UEOPT_QT_CAPTURE_QUALITY").isEmpty()) {
    QFile theme(":/ueopt/qt-theme.qss");
    if(theme.open(QIODevice::ReadOnly))
      static_cast<QApplication*>(QApplication::instance())->setStyleSheet(
        QString::fromUtf8(theme.readAll()));
    page.resize(1080,900);
    page.show();
    QApplication::processEvents();
    auto* control=page.findChild<QPushButton*>("quality-0-1");
    auto* quality=control?control->parentWidget()->parentWidget():nullptr;
    if(!Check(quality && quality->grab().save(
        QString::fromLocal8Bit(qgetenv("UEOPT_QT_CAPTURE_QUALITY"))),
        "quality card visual capture")) return false;
    page.hide();
  }
  auto* default_quality=page.findChild<QPushButton*>("quality-0-1");
  auto* default_status=page.findChild<QLabel*>("quality-detected-0");
  auto* shadow_quality=page.findChild<QPushButton*>("quality-3-2");
  auto* shadow_status=page.findChild<QLabel*>("quality-detected-3");
  auto* default_reset=page.findChild<QPushButton*>("quality-reset-0");
  if(!Check(default_quality && default_status && shadow_quality && shadow_status &&
      default_reset && !default_reset->isVisible() &&
      default_quality->isChecked() &&
      default_status->text().contains(QString::fromUtf8("Predeterminado (1)")) &&
      shadow_quality->isChecked() &&
      shadow_status->text().contains(QString::fromUtf8("Nivel 2 detectado")),
      "modern missing scalability shown as default, existing quality detected")) return false;
  auto* width=page.findChild<QSpinBox*>("display-width");
  if(!Check(width!=nullptr,"display width control")) return false;
  auto* resolution_slider=page.findChild<QSlider*>("display-resolution-slider");
  auto* resolution_value=page.findChild<QLabel*>("resolutionValue");
  if(!Check(resolution_slider && resolution_value &&
      resolution_slider->value()==6 &&
      resolution_value->text().contains("1920 x 1080"),
      "output resolution slider detects existing resolution")) return false;
  resolution_slider->setValue(3);
  if(!Check(page.HasChanges() && width->value()==1280 &&
      resolution_value->text().contains("1280 x 720"),
      "output resolution slider changes staged display")) return false;
  resolution_slider->setValue(6);
  if(!Check(!page.HasChanges() && width->value()==1920,
      "output resolution slider revert clears pending")) return false;
  QPushButton* mode_window=nullptr;
  QPushButton* mode_borderless=nullptr;
  QPushButton* fps_unlimited=nullptr;
  QPushButton* fps_sixty=nullptr;
  QPushButton* rhi_dx11=nullptr;
  QPushButton* rhi_keep=nullptr;
  for(auto* button:page.findChildren<QPushButton*>("displayChoice")) {
    if(button->text()==QString::fromUtf8("Ventana")) mode_window=button;
    if(button->text()==QString::fromUtf8("Sin bordes")) mode_borderless=button;
    if(button->text()==QString::fromUtf8("Sin límite")) fps_unlimited=button;
    if(button->text()=="60") fps_sixty=button;
    if(button->text()==QString::fromUtf8("Forzar DirectX 11")) rhi_dx11=button;
    if(button->text()==QString::fromUtf8("Mantener actual")) rhi_keep=button;
  }
  if(!Check(mode_window && mode_borderless && mode_borderless->isChecked() &&
      fps_unlimited && fps_sixty && fps_sixty->isChecked() &&
      rhi_dx11 && rhi_keep && rhi_keep->isChecked(),
      "display RmlUi-style choice buttons available and selected")) return false;
  mode_window->click();
  if(!Check(page.HasChanges() && mode_window->isChecked(),
      "display window choice staged")) return false;
  mode_borderless->click();
  if(!Check(!page.HasChanges() && mode_borderless->isChecked(),
      "display mode choice revert clears pending")) return false;
  fps_unlimited->click();
  if(!Check(page.HasChanges() && fps_unlimited->isChecked(),
      "display unlimited FPS staged")) return false;
  fps_sixty->click();
  if(!Check(!page.HasChanges() && fps_sixty->isChecked(),
      "display FPS choice revert clears pending")) return false;
  rhi_dx11->click();
  if(!Check(page.HasChanges() && rhi_dx11->isChecked(),
      "RHI optional DirectX 11 staged")) return false;
  rhi_keep->click();
  if(!Check(!page.HasChanges() && rhi_keep->isChecked(),
      "RHI keep current clears pending")) return false;
  width->setValue(1280);
  if(!Check(page.HasChanges(),"modern display width pending")) return false;
  width->setValue(1920);
  if(!Check(!page.HasChanges(),"modern display revert clears pending")) return false;
  default_quality->click();
  if(!Check(page.HasChanges(),"explicit default quality selection is pending")) return false;
  if(!Check(default_reset->isHidden()==false &&
      default_status->text().contains(QString::fromUtf8("Nivel 1 seleccionado")),
      "quality write is explicit and can be reverted")) return false;
  default_reset->click();
  if(!Check(!page.HasChanges(),"reverting missing quality clears pending")) return false;
  auto* quality_low=page.findChild<QPushButton*>("quality-preset-0");
  if(!Check(quality_low!=nullptr,"quality quick profile available")) return false;
  quality_low->click();
  if(!Check(page.HasChanges() &&
      page.findChild<QPushButton*>("quality-0-0")->isChecked() &&
      page.findChild<QPushButton*>("quality-3-0")->isChecked(),
      "quality quick profile stages seven categories")) return false;
  for(size_t i=0;i<ueopt::kScalabilityKeys.size();++i) {
    const auto name=QString::fromLatin1("quality-reset-%1").arg(i);
    auto* reset=page.findChild<QPushButton*>(name);
    if(!Check(reset!=nullptr,name.toLatin1().constData())) return false;
    reset->click();
  }
  if(!Check(!page.HasChanges() && !quality_low->isChecked(),
      "quality quick profile can be reverted without writes")) return false;
  std::string plan,error;
  if(!Check(page.Preview(plan,&error),"modern no-op preview")) return false;
  if(!Check(Read(engine)==engine_original && Read(game)==game_original,
            "modern preview leaves files unchanged")) return false;
  QPushButton* ultra=nullptr;
  QPushButton* balanced=nullptr;
  for(auto* button:page.findChildren<QPushButton*>())
    if(button->accessibleName()==QString::fromUtf8("Ultra optimizado")) {
      ultra=button;
    } else if(button->accessibleName()==QString::fromUtf8("Equilibrado")) {
      balanced=button;
    }
  if(!Check(ultra && balanced && balanced->isChecked() &&
            ultra->findChild<QLabel*>("profileTitle") &&
            ultra->findChild<QLabel*>("profileDescription") &&
            !ultra->findChild<QLabel*>("profileDescription")->text().isEmpty(),
            "modern profile card and default visual selection")) return false;
  ultra->click();
  if(!Check(ultra->isChecked() && !balanced->isChecked() &&
            page.HasChanges() && page.Preview(plan,&error) &&
            plan.find("Engine.ini")!=std::string::npos &&
            plan.find("GameUserSettings.ini")!=std::string::npos,
            "modern preset preview")) return false;
  if(!Check(page.Apply(&error),"modern preset apply")) {
    std::cerr<<error<<"\n";
    return false;
  }
  const auto edited_engine=Read(engine);
  const auto edited_game=Read(game);
  if(!Check(edited_engine.contains("r.ScreenPercentage=65") &&
            edited_engine.contains("Unrelated=Keep") &&
            edited_game.contains("ResolutionSizeX=1280") &&
            edited_game.contains("ResolutionSizeY=720") &&
            edited_game.contains("sg.ShadowQuality=0"),"modern applied values"))
    return false;
  if(!Check(!page.HasChanges(),"modern pending state cleared")) return false;
  auto* refraction=page.findChild<QtSwitch*>("refraction");
  if(!Check(refraction && refraction->isChecked(),
            "modern graphics state after saving")) return false;
  refraction->setChecked(false);
  if(!Check(page.HasChanges() && page.Apply(&error),
            "modern second edit after saving")) return false;
  if(!Check(Read(engine).contains("r.RefractionQuality=0"),
            "modern second edit written")) return false;
  refraction->setChecked(true);
  if(!Check(page.HasChanges() && page.Apply(&error) &&
            Read(engine).contains("r.RefractionQuality=2"),
            "modern repeated toggle follows newly saved state")) return false;
  if(!Check(page.Restore(&error),"modern restore backup")) return false;
  if(!Check(Read(engine)==engine_original && Read(game)==game_original,
            "modern restore kept original bytes")) return false;
  return true;
}
bool Modern() {return ModernInFolder("WindowsNoEditor",false);}
bool ModernPC() {return ModernInFolder("PC",true);}
bool UnifiedGraphics() {
  QTemporaryDir directory;
  if(!Check(directory.isValid(),"unified graphics temporary directory"))return false;
  const QString config=directory.path()+"/Saved/Config/WindowsNoEditor";
  if(!Check(QDir().mkpath(config),"unified graphics config directory"))return false;
  const QString engine=config+"/Engine.ini";
  const QByteArray original("[SystemSettings]\r\n"
    "r.Shadow.DistanceScale=1.37\r\n"
    "r.AOGlobalDFResolution=777\r\n"
    "r.ParticleLightQuality=2\r\n"
    "r.SkeletalMeshLODBias=-1 ; original\r\n"
    "r.ParticleLODBias=2\r\n"
    "r.Streaming.MipBias=2\r\n"
    "r.MaterialQualityLevel=1\r\n"
    "r.TranslucencyLightingVolumeDim=64\r\n"
    "r.TranslucencyVolumeBlur=1\r\n"
    "r.FilmGrain=1\r\n"
    "r.DynamicGlobalIlluminationMethod=3 ; original method\r\n"
    "r.ReflectionMethod=1\r\n"
    "r.Atmosphere=1\r\n"
    "r.Lumen.Reflections.Allow=1\r\n"
    "r.Lumen.TranslucencyReflections.FrontLayer.Allow=1\r\n"
    "r.ViewDistanceScale=1.00\r\n"
    "r.Shadow.MaxResolution=512\r\n"
    "foliage.DensityScale=1.00\r\n"
    "r.SSS.Quality=-1\r\n"
    "r.Streaming.Boost=1\r\n"
    "r.Streaming.HiddenPrimitiveScale=0.5\r\n"
    "r.TextureStreaming=1\r\n"
    "Unrelated=Preserve\r\n");
  if(!Check(Write(engine,original),"unified graphics fixture"))return false;
  ueopt::ScanResult scan;
  scan.engine.generation=ueopt::UnrealGeneration::UE5;
  ueopt::Config entry;
  entry.path=std::filesystem::path(engine.toStdWString());
  entry.category="Engine.ini";
  entry.source="LocalAppData";
  scan.configs.push_back(entry);
  QtModernPage page(scan);
  auto* shadow=page.findChild<QSlider*>("graphic-quality-slider-shadow-distance");
  auto* field=page.findChild<QSlider*>("graphic-quality-slider-global-df-resolution");
  auto* shadow_reset=page.findChild<QPushButton*>("graphic-quality-reset-shadow-distance");
  auto* field_reset=page.findChild<QPushButton*>("graphic-quality-reset-global-df-resolution");
  auto* shadow_status=page.findChild<QLabel*>("graphic-quality-status-shadow-distance");
  auto* field_status=page.findChild<QLabel*>(
    "graphic-quality-status-global-df-resolution");
  auto* fxaa=page.findChild<QSlider*>("fxaaSlider");
  auto* grain=page.findChild<QtSwitch*>("film-grain");
  bool described=true;
  for(int i=0;i<5;++i) {
    auto* hint=page.findChild<QLabel*>("basic-effect-hint-"+QString::number(i));
    described=described && hint && hint->text().size()>35;
  }
  for(const auto& effect:ueopt::kGraphicsEffects) {
    if(std::string(effect.slug)=="particle-lights" ||
       !ueopt::GraphicsEffectAvailable(effect,scan.engine.generation))continue;
    auto* hint=page.findChild<QLabel*>(
      QString::fromLatin1("graphic-effect-hint-")+effect.slug);
    described=described && hint && hint->text().size()>20 &&
      !hint->text().startsWith("r.");
  }
  for(const auto& option:ueopt::kGraphicsQualityOptions) {
    if(!ueopt::GraphicsQualityAvailable(option,scan.engine.generation))continue;
    const auto slug=QString::fromLatin1(option.slug);
    auto* hint=page.findChild<QLabel*>(slug=="fxaa-quality"?
      QString("fxaa-hint"):"graphic-quality-hint-"+slug);
    described=described && hint && hint->text().size()>20 &&
      !hint->text().contains(QString::fromLatin1(option.cvar),Qt::CaseInsensitive);
    if(slug=="dynamic-gi" || slug=="reflection-method")
      described=described && page.findChild<QComboBox*>("graphic-quality-method-"+slug);
    else if(slug=="streaming-all-mips" || slug=="texture-streaming")
      described=described && page.findChild<QtSwitch*>("graphic-quality-switch-"+slug);
    else {
      auto* slider=page.findChild<QSlider*>(slug=="fxaa-quality"?
        QString("fxaaSlider"):"graphic-quality-slider-"+slug);
      const int count=int(std::count_if(option.values.begin(),option.values.end(),
        [](const char* value){return value!=nullptr;}));
      described=described && slider && slider->minimum()==0 && slider->maximum()==count-1;
    }
  }
  const QRegularExpression technical(QStringLiteral("\\b(?:r|s|sg|grass|foliage)\\.[a-z][a-z0-9_.]*"),
    QRegularExpression::CaseInsensitiveOption);
  for(auto* hint:page.findChildren<QLabel*>()) {
    if(hint->objectName()!="hint" && !hint->property("description").toBool())continue;
    const QString text=hint->text().trimmed();
    if(technical.match(text).hasMatch()) {
      std::cerr<<"Technical description still visible: "<<
        text.toStdString()<<"\n";
      described=false;
    }
  }
  if(!Check(described,"modern graphics and advanced controls have readable descriptions"))
    return false;
  QFile theme(":/ueopt/qt-theme.qss");
  if(!Check(theme.open(QIODevice::ReadOnly),"graphics alignment theme available"))
    return false;
  static_cast<QApplication*>(QApplication::instance())->setStyleSheet(
    QString::fromUtf8(theme.readAll()));
  QMessageBox confirmation(QMessageBox::Question,"UEOptimizer",
    QString::fromUtf8("¿Aplicar los cambios seleccionados?"),
    QMessageBox::Yes|QMessageBox::No);
  confirmation.setInformativeText("Engine.ini: r.ScreenPercentage = 65");
  confirmation.setDetailedText("[SystemSettings]\nr.ScreenPercentage=65");
  confirmation.setButtonText(QMessageBox::Yes,QString::fromUtf8("Aplicar"));
  confirmation.setButtonText(QMessageBox::No,QString::fromUtf8("Cancelar"));
  confirmation.show();
  QApplication::processEvents();
  const auto dialog_image=confirmation.grab().toImage();
  const QColor dialog_background=dialog_image.pixelColor(4,4);
  const bool dark_dialog=dialog_background.lightness()<100 &&
    confirmation.palette().color(QPalette::WindowText).lightness()>180;
  if(!qgetenv("UEOPT_QT_CAPTURE_DIALOG").isEmpty())
    dialog_image.save(QString::fromLocal8Bit(qgetenv("UEOPT_QT_CAPTURE_DIALOG")));
  for(auto* button:confirmation.buttons())
    if(confirmation.standardButton(button)==QMessageBox::NoButton) {
      button->click();
      break;
    }
  QApplication::processEvents();
  auto* details=confirmation.findChild<QTextEdit*>();
  const bool dark_details=details && details->isVisible() &&
    details->palette().color(QPalette::Base).lightness()<100 &&
    details->palette().color(QPalette::Text).lightness()>180;
  confirmation.hide();
  if(!Check(dark_dialog && dark_details,"confirmation dialog uses readable dark theme")) return false;
  auto* sss_hint=page.findChild<QLabel*>("graphic-effect-hint-sss-half-res");
  if(!Check(sss_hint && sss_hint->text().contains("piel") &&
      !sss_hint->text().contains("variantes"),"SSS description uses plain language"))
    return false;
  page.resize(1100,960);
  page.show();
  QApplication::processEvents();
  auto* shadow_resolution=page.findChild<QSlider*>("memory-slider-r.Shadow.MaxResolution");
  auto* reference=shadow_resolution?
    shadow_resolution->parentWidget()->findChild<QLabel*>("hint"):nullptr;
  bool aligned=reference && QFontInfo(reference->font()).pixelSize()==11;
  const int reference_x=aligned?
    reference->mapToGlobal(QPoint(0,0)).x():0;
  for(const char* name:{"basic-effect-hint-0","basic-effect-hint-2",
                        "graphic-effect-hint-contact-shadows",
                        "graphic-effect-hint-fog",
                        "graphic-quality-hint-shadow-distance",
                        "graphic-quality-hint-global-df-resolution",
                        "film-grain-hint","fxaa-hint"}) {
    auto* label=page.findChild<QLabel*>(QString::fromLatin1(name));
    aligned=aligned && label && QFontInfo(label->font()).pixelSize()==11 &&
      label->mapToGlobal(QPoint(0,0)).x()==reference_x &&
      label->palette().color(QPalette::WindowText)==
        reference->palette().color(QPalette::WindowText);
  }
  page.hide();
  if(!Check(aligned,"graphics descriptions match shadow resolution font and alignment"))
    return false;
  if(!Check(shadow && field && shadow_reset && field_reset &&
      shadow_status && field_status && fxaa && grain &&
      !page.findChild<QtSwitch*>("particle-lights") &&
      shadow_status->text().contains("1.37") &&
      field_status->text().contains("777") &&
      shadow_reset->isHidden() && field_reset->isHidden() &&
      !page.HasChanges() && Read(engine)==original,
      "unified graphics preserves nonstandard settings and hides particle lights"))
    return false;
  shadow->setValue(5);
  field->setValue(2);
  if(!Check(page.HasChanges() && !shadow_reset->isHidden() &&
      !field_reset->isHidden() && Read(engine)==original,
      "unified graphics sliders stage without writing"))return false;
  shadow_reset->click();
  field_reset->click();
  if(!Check(!page.HasChanges() && shadow_reset->isHidden() &&
      field_reset->isHidden() && shadow_status->text().contains("1.37") &&
      field_status->text().contains("777") && Read(engine)==original,
      "unified graphics slider revert preserves nonstandard values"))return false;
  shadow->setValue(3);
  field->setValue(2);
  std::string preview,error;
  if(!Check(page.Preview(preview,&error) &&
      preview.find("r.shadow.distancescale")!=std::string::npos &&
      preview.find("r.aoglobaldfresolution")!=std::string::npos &&
      Read(engine)==original,"unified graphics preview is read-only"))return false;
  if(!Check(page.Apply(&error) && !page.HasChanges() &&
      Read(engine).contains("r.Shadow.DistanceScale=1.00") &&
      Read(engine).contains("r.AOGlobalDFResolution=256") &&
      Read(engine).contains("r.ParticleLightQuality=2") &&
      Read(engine).contains("Unrelated=Preserve") &&
      shadow_reset->isHidden() && field_reset->isHidden() &&
      shadow_status->text().contains("Detectado: 1.00") &&
      field_status->text().contains("Detectado: 256"),
      "unified graphics sliders apply through shared backend"))return false;
  if(!Check(page.Restore(&error) && Read(engine)==original,
      "unified graphics restore keeps original bytes"))return false;
  QtModernPage extreme_page(scan);
  auto* skeletal=extreme_page.findChild<QSlider*>("graphic-quality-slider-skeletal-lod-bias");
  auto* particle=extreme_page.findChild<QSlider*>("graphic-quality-slider-particle-lod-bias");
  auto* mip=extreme_page.findChild<QSlider*>("memory-slider-r.Streaming.MipBias");
  auto* material=extreme_page.findChild<QSlider*>("graphic-quality-slider-material-quality");
  auto* transparency=extreme_page.findChild<QSlider*>("graphic-quality-slider-translucency-resolution");
  auto* blur=extreme_page.findChild<QtSwitch*>("translucency-blur");
  auto* skeletal_status=extreme_page.findChild<QLabel*>("graphic-quality-status-skeletal-lod-bias");
  auto* skeletal_reset=extreme_page.findChild<QPushButton*>("graphic-quality-reset-skeletal-lod-bias");
  if(!Check(skeletal && particle && mip && material && transparency && blur &&
      skeletal_status && skeletal_reset && skeletal_status->text().contains("-1") &&
      skeletal->maximum()==10 && particle->maximum()==10 && mip->maximum()==10 &&
      !extreme_page.HasChanges() && Read(engine)==original,"extreme settings load without writing"))return false;
  skeletal->setValue(10);
  skeletal_reset->click();
  if(!Check(!extreme_page.HasChanges() && skeletal_status->text().contains("-1"),
      "skeletal LOD revert preserves signed detected value"))return false;
  skeletal->setValue(10);
  particle->setValue(10);
  mip->setValue(10);
  material->setValue(0);
  transparency->setValue(0);
  blur->setChecked(false);
  if(!Check(extreme_page.Preview(preview,&error) && Read(engine)==original &&
      preview.find("r.skeletalmeshlodbias")!=std::string::npos &&
      preview.find("r.particlelodbias")!=std::string::npos &&
      preview.find("r.streaming.mipbias")!=std::string::npos &&
      preview.find("r.materialqualitylevel")!=std::string::npos &&
      preview.find("r.translucencylightingvolumedim")!=std::string::npos &&
      preview.find("r.translucencyvolumeblur")!=std::string::npos,
      "extreme settings preview is read-only"))return false;
  if(!Check(extreme_page.Apply(&error) && !extreme_page.HasChanges() &&
      Read(engine).contains("r.SkeletalMeshLODBias=10 ; original") &&
      Read(engine).contains("r.ParticleLODBias=10") &&
      Read(engine).contains("r.Streaming.MipBias=10") &&
      Read(engine).contains("r.MaterialQualityLevel=0") &&
      Read(engine).contains("r.TranslucencyLightingVolumeDim=24") &&
      Read(engine).contains("r.TranslucencyVolumeBlur=0") &&
      Read(engine).contains("r.ParticleLightQuality=2"),
      "extreme settings write only selected values"))return false;
  if(!Check(extreme_page.Restore(&error) && Read(engine)==original,
      "extreme settings restore original bytes"))return false;
  QtModernPage experimental(scan);
  auto* gi=experimental.findChild<QComboBox*>("graphic-quality-method-dynamic-gi");
  auto* reflections=experimental.findChild<QComboBox*>("graphic-quality-method-reflection-method");
  auto* gi_status=experimental.findChild<QLabel*>("graphic-quality-status-dynamic-gi");
  auto* lumen=experimental.findChild<QtSwitch*>("lumen-reflections");
  auto* translucent=experimental.findChild<QtSwitch*>("lumen-translucency-reflections");
  auto* view=experimental.findChild<QSlider*>("memory-slider-r.ViewDistanceScale");
  auto* shadow_low=experimental.findChild<QSlider*>("memory-slider-r.Shadow.MaxResolution");
  auto* foliage_low=experimental.findChild<QSlider*>("memory-slider-foliage.DensityScale");
  auto* boost=experimental.findChild<QSlider*>("graphic-quality-slider-streaming-boost");
  auto* hidden=experimental.findChild<QSlider*>("graphic-quality-slider-streaming-hidden-scale");
  auto* texture=experimental.findChild<QtSwitch*>("graphic-quality-switch-texture-streaming");
  auto* group=experimental.findChild<QWidget*>("graphics-group-experimental");
  auto* sss=experimental.findChild<QLabel*>("graphic-quality-status-sss-quality");
  if(!Check(gi && reflections && gi_status && lumen && translucent && view && shadow_low && foliage_low && boost && hidden && texture && group && sss &&
      group->isAncestorOf(gi) && group->isAncestorOf(reflections) && group->isAncestorOf(lumen) &&
      gi->count()==3 && gi->currentIndex()==-1 && gi_status->text().contains("3") &&
      sss->text().contains(QString::fromUtf8("Automática")) &&
      !experimental.findChild<QtSwitch*>("atmospheric-fog") &&
      !experimental.HasChanges() && Read(engine)==original,
      "UE5 experimental methods and signed values load without writing"))return false;
  gi->setCurrentIndex(0);
  reflections->setCurrentIndex(0);
  lumen->setChecked(false);
  translucent->setChecked(false);
  view->setValue(0);
  shadow_low->setValue(0);
  foliage_low->setValue(1);
  boost->setValue(0);
  hidden->setValue(0);
  texture->setChecked(false);
  experimental.findChild<QPushButton*>("graphic-quality-reset-texture-streaming")->click();
  if(!Check(texture->isChecked() && experimental.Preview(preview,&error) &&
      preview.find("r.dynamicglobalilluminationmethod")!=std::string::npos &&
      preview.find("r.streaming.boost")!=std::string::npos && Read(engine)==original,
      "experimental preview is read-only and texture switch can revert"))return false;
  if(!Check(experimental.Apply(&error) && !experimental.HasChanges() &&
      Read(engine).contains("r.DynamicGlobalIlluminationMethod=0 ; original method") &&
      Read(engine).contains("r.ReflectionMethod=0") &&
      Read(engine).contains("r.Lumen.Reflections.Allow=0") &&
      Read(engine).contains("r.Lumen.TranslucencyReflections.FrontLayer.Allow=0") &&
      Read(engine).contains("r.ViewDistanceScale=0.02") &&
      Read(engine).contains("r.Shadow.MaxResolution=32") &&
      Read(engine).contains("foliage.DensityScale=0.10") &&
      Read(engine).contains("r.Streaming.Boost=0") &&
      Read(engine).contains("r.Streaming.HiddenPrimitiveScale=0") &&
      Read(engine).contains("r.TextureStreaming=1") &&
      Read(engine).contains("Unrelated=Preserve") &&
      experimental.Restore(&error) && Read(engine)==original,
      "experimental settings apply and restore exact original bytes"))return false;
  scan.engine.generation=ueopt::UnrealGeneration::UE4;
  QtModernPage classic(scan);
  auto* atmosphere=classic.findChild<QtSwitch*>("atmospheric-fog");
  auto* fog_group=classic.findChild<QWidget*>("graphics-group-fog");
  if(!Check(atmosphere && fog_group && fog_group->isAncestorOf(atmosphere) &&
      !classic.findChild<QComboBox*>("graphic-quality-method-dynamic-gi") &&
      !classic.findChild<QComboBox*>("graphic-quality-method-reflection-method") &&
      !classic.findChild<QtSwitch*>("lumen-reflections") &&
      !classic.findChild<QtSwitch*>("lumen-translucency-reflections") && !classic.HasChanges(),
      "legacy atmosphere is restricted to UE4"))return false;
  atmosphere->setChecked(false);
  if(!Check(classic.Preview(preview,&error) && Read(engine)==original &&
      classic.Apply(&error) && Read(engine).contains("r.Atmosphere=0") &&
      Read(engine).contains("r.DynamicGlobalIlluminationMethod=3 ; original method") &&
      classic.Restore(&error) && Read(engine)==original,
      "UE4 atmosphere apply and restore preserve UE5 keys"))return false;
  scan.engine.generation=ueopt::UnrealGeneration::UE4OrUE5;
  QtModernPage ambiguous(scan);
  if(!Check(!ambiguous.findChild<QtSwitch*>("atmospheric-fog") &&
      !ambiguous.findChild<QComboBox*>("graphic-quality-method-dynamic-gi") &&
      ambiguous.findChild<QSlider*>("graphic-quality-slider-streaming-boost") &&
      !ambiguous.HasChanges(),"ambiguous generation only shows shared settings"))return false;
  return true;
}
bool NonstandardValues() {
  QTemporaryDir directory;
  if(!Check(directory.isValid(),"advanced temporary directory")) return false;
  const QString config=directory.path()+"/Saved/Config/WindowsNoEditor";
  if(!Check(QDir().mkpath(config),"advanced config directory")) return false;
  const QString engine=config+"/Engine.ini";
  const QString game=config+"/GameUserSettings.ini";
  const QByteArray original("[SystemSettings]\r\n"
    "r.Streaming.PoolSize=1536\r\n"
    "r.Streaming.MipBias=4\r\n"
    "grass.DensityScale=0.75\r\n"
    "foliage.DensityScale=0.62\r\n"
    "r.MaxAnisotropy=3\r\n"
    "r.VolumetricFog.GridPixelSize=24\r\n"
    "r.DetailMode=2\r\n"
    "r.Tonemapper.Quality=3\r\n"
    "r.Tonemapper.Sharpen=2.5\r\n"
    "r.ShaderPipelineCache.StartupMode=3\r\n"
    "s.AsyncLoadingTimeLimit=2.5\r\n"
    "r.Streaming.FramesForFullUpdate=19\r\n"
    "r.ShaderPipelineCache.BackgroundBatchSize=40\r\n"
    "r.ShaderPipelineCache.BatchSize=72\r\n"
    "r.ShaderPipelineCache.BatchTime=45\r\n"
    "r.Streaming.LimitPoolSizeToVRAM=1\r\n"
    "Unrelated=Keep\r\n"
    "[Core.Log]\r\nGlobal=Error\r\n");
  const QByteArray game_original("[/Script/Engine.GameUserSettings]\n"
    "ResolutionSizeX=1536\nResolutionSizeY=864\n"
    "[ScalabilityGroups]\nsg.TextureQuality=4\n");
  if(!Check(Write(engine,original) && Write(game,game_original),
            "advanced fixture")) return false;
  ueopt::ScanResult scan;
  scan.engine.generation=ueopt::UnrealGeneration::UE4;
  ueopt::Config entry;
  entry.path=std::filesystem::path(engine.toStdWString());
  entry.category="Engine.ini";
  entry.source="LocalAppData";
  scan.configs.push_back(entry);
  QtModernPage page(scan);
  auto* unusual_quality=page.findChild<QLabel*>("quality-detected-4");
  auto* level_three=page.findChild<QPushButton*>("quality-4-3");
  auto* restore_quality=page.findChild<QPushButton*>("quality-reset-4");
  if(!Check(unusual_quality && level_three && restore_quality &&
      unusual_quality->text().contains(QString::fromUtf8("Nivel 4 detectado")) &&
      !level_three->isChecked() && restore_quality->isHidden(),
      "scalability level 4 is detected without normalizing to level 3")) return false;
  auto* custom_slider=page.findChild<QSlider*>("display-resolution-slider");
  auto* custom_text=page.findChild<QLabel*>("resolutionValue");
  if(!Check(custom_slider && custom_slider->value()==5 && custom_text &&
      custom_text->text().contains(QString::fromUtf8("1536 x 864 (personalizada)")),
      "nonstandard output resolution preserved visually")) return false;
  auto* pool=page.findChild<QSlider*>("memory-slider-r.Streaming.PoolSize");
  auto* pool_undo=page.findChild<QPushButton*>("memory-r.Streaming.PoolSize-undo");
  auto* pool_status=page.findChild<QLabel*>("memory-status-r.Streaming.PoolSize");
  auto* mip=page.findChild<QSlider*>("memory-slider-r.Streaming.MipBias");
  auto* mip_undo=page.findChild<QPushButton*>("memory-r.Streaming.MipBias-undo");
  auto* mip_status=page.findChild<QLabel*>("memory-status-r.Streaming.MipBias");
  auto* grass=page.findChild<QSlider*>("memory-slider-grass.DensityScale");
  auto* grass_undo=page.findChild<QPushButton*>("memory-grass.DensityScale-undo");
  auto* foliage=page.findChild<QSlider*>("memory-slider-foliage.DensityScale");
  auto* foliage_undo=page.findChild<QPushButton*>("memory-foliage.DensityScale-undo");
  auto* foliage_status=page.findChild<QLabel*>("memory-status-foliage.DensityScale");
  auto* aa_keep=page.findChild<QPushButton*>("memory-r.AntiAliasingMethod-keep");
  auto* aa_taa=page.findChild<QPushButton*>("memory-r.AntiAliasingMethod-2");
  auto* log_keep=page.findChild<QPushButton*>("logging-keep");
  auto* log_warning=page.findChild<QPushButton*>("logging-2");
  auto* log_status=page.findChild<QLabel*>("logging-status");
  auto* pso_keep=page.findChild<QPushButton*>("memory-r.ShaderPipelineCache.StartupMode-keep");
  auto* pso_background=page.findChild<QPushButton*>(
    "memory-r.ShaderPipelineCache.StartupMode-2");
  auto* pso_status=page.findChild<QLabel*>("memory-status-r.ShaderPipelineCache.StartupMode");
  auto* async_slider=page.findChild<QSlider*>("pso-slider-s.AsyncLoadingTimeLimit");
  auto* async_keep=page.findChild<QPushButton*>("pso-keep-s.AsyncLoadingTimeLimit");
  auto* async_status=page.findChild<QLabel*>("pso-status-s.AsyncLoadingTimeLimit");
  auto* texture_status=page.findChild<QLabel*>(
    "pso-status-r.Streaming.FramesForFullUpdate");
  auto* batch_status=page.findChild<QLabel*>(
    "pso-status-r.ShaderPipelineCache.BackgroundBatchSize");
  auto* fast_batch_status=page.findChild<QLabel*>(
    "pso-status-r.ShaderPipelineCache.BatchSize");
  auto* time_status=page.findChild<QLabel*>(
    "pso-status-r.ShaderPipelineCache.BatchTime");
  auto* stream_keep=page.findChild<QPushButton*>(
    "memory-r.Streaming.LimitPoolSizeToVRAM-keep");
  auto* stream_off=page.findChild<QPushButton*>(
    "memory-r.Streaming.LimitPoolSizeToVRAM-0");
  auto* stream_status=page.findChild<QLabel*>(
    "memory-status-r.Streaming.LimitPoolSizeToVRAM");
  auto* anisotropy=page.findChild<QSlider*>("memory-slider-r.MaxAnisotropy");
  auto* anisotropy_status=page.findChild<QLabel*>("memory-status-r.MaxAnisotropy");
  auto* anisotropy_undo=page.findChild<QPushButton*>("memory-r.MaxAnisotropy-undo");
  auto* fog_grid=page.findChild<QSlider*>("memory-slider-r.VolumetricFog.GridPixelSize");
  auto* fog_status=page.findChild<QLabel*>("memory-status-r.VolumetricFog.GridPixelSize");
  auto* fog_undo=page.findChild<QPushButton*>("memory-r.VolumetricFog.GridPixelSize-undo");
  auto* detail_level=page.findChild<QSlider*>("effect-slider-detail-mode");
  auto* detail_status=page.findChild<QLabel*>("effect-status-detail-mode");
  auto* detail_undo=page.findChild<QPushButton*>("effect-reset-detail-mode");
  auto* tonemapper=page.findChild<QSlider*>("effect-slider-tonemapper");
  auto* tone_status=page.findChild<QLabel*>("effect-status-tonemapper");
  auto* tone_undo=page.findChild<QPushButton*>("effect-reset-tonemapper");
  auto* sharpen=page.findChild<QSlider*>("r.Tonemapper.Sharpen");
  auto* sharpen_value=sharpen?
    sharpen->parentWidget()->findChild<QLabel*>("sliderValue"):nullptr;
  int sections=0;
  QFrame* graphics_section=nullptr;
  QFrame* memory_section=nullptr;
  QFrame* pso_section=nullptr;
  QFrame* logging_section=nullptr;
  for(auto* card:page.findChildren<QFrame*>("card")) {
    if(card->property("modernSection").toString()=="graphics")
      graphics_section=card;
    if(card->property("advancedSection").isValid()) {
      ++sections;
      if(card->property("advancedSection").toString()=="memory")
        memory_section=card;
      if(card->property("advancedSection").toString()=="extras")
        pso_section=card;
      if(card->property("advancedSection").toString()=="logging")
        logging_section=card;
    }
  }
  const std::array<const char*,6> graphic_groups{{
    "shadows","antialiasing","fog","effects","detail","experimental"}};
  bool grouped=graphics_section!=nullptr;
  for(const char* group:graphic_groups) {
    auto* section=page.findChild<QWidget*>(QString::fromLatin1("graphics-group-")+group);
    auto* heading=section?section->findChild<QLabel*>("graphicsGroupTitle"):nullptr;
    auto* description=section?section->findChild<QLabel*>("graphicsGroupHint"):nullptr;
    grouped=grouped && section && section->parentWidget()==graphics_section &&
      section->property("graphicsGroup").toBool() && heading && description &&
      heading->alignment()==Qt::AlignHCenter &&
      description->alignment()==Qt::AlignHCenter;
  }
  auto* shadows_group=page.findChild<QWidget*>("graphics-group-shadows");
  auto* antialiasing_group=page.findChild<QWidget*>("graphics-group-antialiasing");
  auto* fog_group=page.findChild<QWidget*>("graphics-group-fog");
  auto* effects_group=page.findChild<QWidget*>("graphics-group-effects");
  auto* detail_group=page.findChild<QWidget*>("graphics-group-detail");
  auto* directional=page.findChild<QSlider*>("graphic-quality-slider-shadow-distance");
  auto* distance_field=page.findChild<QSlider*>(
    "graphic-quality-slider-global-df-resolution");
  auto* additional_title=logging_section?
    logging_section->findChild<QLabel*>("cardLabel"):nullptr;
  const auto* advanced_layout=memory_section?memory_section->parentWidget()->layout():nullptr;
  const bool ordered=graphics_section && memory_section && pso_section &&
    logging_section && advanced_layout &&
    advanced_layout->indexOf(memory_section)==0 &&
    advanced_layout->indexOf(pso_section)==1 &&
    advanced_layout->indexOf(logging_section)==2 &&
    page.layout()->indexOf(graphics_section)<
      page.layout()->indexOf(memory_section->parentWidget());
  const auto logging_buttons=logging_section?
    logging_section->findChildren<QAbstractButton*>():QList<QAbstractButton*>{};
  auto* crash_diagnostics=page.findChild<QPushButton*>("gpu-crash-disable");
  if(!Check(sections==3 && grouped && ordered && directional && distance_field &&
      shadows_group->findChild<QSlider*>("graphic-quality-slider-shadow-distance") &&
      antialiasing_group->findChild<QSlider*>("fxaaSlider") &&
      antialiasing_group->findChild<QPushButton*>("memory-r.AntiAliasingMethod-keep") &&
      fog_group->findChild<QSlider*>("memory-slider-r.VolumetricFog.GridPixelSize") &&
      effects_group->findChild<QtSwitch*>("film-grain") &&
      detail_group->findChild<QSlider*>("graphic-quality-slider-global-df-resolution") &&
      !page.findChild<QtSwitch*>("particle-lights") &&
      logging_buttons.size()==5 && crash_diagnostics &&
      logging_buttons.contains(crash_diagnostics) &&
      std::all_of(logging_buttons.begin(),logging_buttons.end(),
        [](QAbstractButton* button){return qobject_cast<QPushButton*>(button)!=nullptr;}) &&
      additional_title && additional_title->text()==QString::fromUtf8("Ajustes adicionales"),
      "centered graphic sections, memory order and no duplicate logging tweaks"))
    return false;
  if(!qgetenv("UEOPT_QT_CAPTURE_ADVANCED").isEmpty() ||
     !qgetenv("UEOPT_QT_CAPTURE_PSO").isEmpty() ||
     !qgetenv("UEOPT_QT_CAPTURE_LOGGING").isEmpty() ||
     !qgetenv("UEOPT_QT_CAPTURE_GRAPHICS").isEmpty()) {
    QFile theme(":/ueopt/qt-theme.qss");
    if(theme.open(QIODevice::ReadOnly))
      static_cast<QApplication*>(QApplication::instance())->setStyleSheet(
        QString::fromUtf8(theme.readAll()));
    page.resize(1150,960);
    page.show();
    QApplication::processEvents();
    bool graphic_headings_styled=true;
    for(const char* group:graphic_groups) {
      auto* section=page.findChild<QWidget*>(QString::fromLatin1("graphics-group-")+group);
      auto* heading=section?section->findChild<QLabel*>("graphicsGroupTitle"):nullptr;
      auto* description=section?section->findChild<QLabel*>("graphicsGroupHint"):nullptr;
      graphic_headings_styled=graphic_headings_styled && heading && description &&
        QFontInfo(heading->font()).pixelSize()==19 &&
        QFontInfo(description->font()).pixelSize()==11 &&
        std::abs(heading->mapToGlobal(QPoint(heading->width()/2,0)).x()-
          section->mapToGlobal(QPoint(section->width()/2,0)).x())<=2;
    }
    if(!Check(graphic_headings_styled,"graphic category headings are larger and centered"))
      return false;
    if(!qgetenv("UEOPT_QT_CAPTURE_GRAPHICS").isEmpty() &&
       !Check(graphics_section && graphics_section->grab(
        QRect(0,0,graphics_section->width(),
          std::min(1800,graphics_section->height()))).save(
        QString::fromLocal8Bit(qgetenv("UEOPT_QT_CAPTURE_GRAPHICS"))),
        "unified graphics card visual capture")) return false;
    if(!qgetenv("UEOPT_QT_CAPTURE_ADVANCED").isEmpty() &&
       !Check(memory_section && memory_section->grab().save(
        QString::fromLocal8Bit(qgetenv("UEOPT_QT_CAPTURE_ADVANCED"))),
        "memory card visual capture")) return false;
    if(!qgetenv("UEOPT_QT_CAPTURE_PSO").isEmpty() &&
       !Check(pso_section && pso_section->grab().save(
        QString::fromLocal8Bit(qgetenv("UEOPT_QT_CAPTURE_PSO"))),
        "PSO card visual capture")) return false;
    if(!qgetenv("UEOPT_QT_CAPTURE_LOGGING").isEmpty() &&
       !Check(logging_section && logging_section->grab().save(
        QString::fromLocal8Bit(qgetenv("UEOPT_QT_CAPTURE_LOGGING"))),
        "logging card visual capture")) return false;
    page.hide();
  }
  if(!Check(pool && pool_undo && pool_status && mip && mip_undo && mip_status &&
      grass && grass_undo && foliage && foliage_undo && foliage_status &&
      aa_keep && aa_taa &&
      log_keep && log_warning && log_status && pso_keep &&
      pso_background && pso_status && async_slider && async_keep && async_status &&
      texture_status && batch_status && fast_batch_status && time_status &&
      stream_keep && stream_off && stream_status &&
      anisotropy && anisotropy_status && anisotropy_undo &&
      fog_grid && fog_status && fog_undo && detail_level && detail_status &&
      detail_undo && tonemapper && tone_status && tone_undo && sharpen_value &&
      pool->value()==2 && pool_undo->isHidden() &&
      pool_status->text().contains("1536 MB") &&
      pool_status->text().contains(QString::fromUtf8("fuera de opciones")) &&
      mip->value()==4 && mip_undo->isHidden() &&
      mip_status->text().contains("4") &&
      grass->value()==2 && grass_undo->isHidden() &&
      foliage->value()==2 && foliage_undo->isHidden() &&
      foliage_status->text().contains("62%") &&
      aa_keep->isChecked() && aa_taa->text()=="TAA" &&
      log_keep->isChecked() && log_status->text().contains(QString::fromUtf8("Solo errores")) &&
      pso_keep->isChecked() && pso_status->text().contains("3") &&
      async_keep->isChecked() && async_status->text().contains("2.50 ms") &&
      async_status->text().contains(QString::fromUtf8("fuera de opciones")) &&
      texture_status->text().contains("19") &&
      texture_status->text().contains(QString::fromUtf8("fuera de opciones")) &&
      batch_status->text().contains("40") &&
      fast_batch_status->text().contains("72") &&
      time_status->text().contains("45") &&
      stream_keep->isChecked() && !stream_off->isChecked() &&
      stream_status->text().contains("1") &&
      anisotropy->maximum()==4 && anisotropy->value()==1 &&
      anisotropy_status->text().contains("3x") &&
      fog_grid->maximum()==3 && fog_grid->value()==1 &&
      fog_status->text().contains("24 px") &&
      detail_level->maximum()==1 && detail_status->text().contains("2 (") &&
      tonemapper->maximum()==1 && tone_status->text().contains("3 (") &&
      sharpen_value->text().contains(QString::fromUtf8("Actual: 25 (fuera de opciones)")),
      "advanced nonstandard values shown accurately")) return false;
  std::string preview,error;
  if(!Check(!page.HasChanges() && page.Preview(preview,&error) &&
      Read(engine)==original && Read(game)==game_original,
      "advanced nonstandard values do not write on load")) return false;
  anisotropy->setValue(4);
  fog_grid->setValue(3);
  detail_level->setValue(0);
  tonemapper->setValue(0);
  if(!Check(page.HasChanges() && !anisotropy_undo->isHidden() &&
      !fog_undo->isHidden() && !detail_undo->isHidden() && !tone_undo->isHidden() &&
      page.Preview(preview,&error) && Read(engine)==original,
      "four converted sliders stage only explicit changes")) return false;
  anisotropy_undo->click();
  fog_undo->click();
  detail_undo->click();
  tone_undo->click();
  if(!Check(!page.HasChanges() && anisotropy_status->text().contains("3x") &&
      fog_status->text().contains("24 px") && detail_status->text().contains("2 (") &&
      tone_status->text().contains("3 (") && Read(engine)==original,
      "four converted sliders revert exact detected values")) return false;
  log_warning->click();
  if(!Check(page.HasChanges() && log_warning->isChecked() &&
      Read(engine)==original && page.Preview(preview,&error) &&
      preview.find("Warning")!=std::string::npos,
      "logging is staged only after explicit selection")) return false;
  log_keep->click();
  if(!Check(!page.HasChanges() && log_keep->isChecked() &&
      Read(engine)==original,"logging keep restores nonwriting state")) return false;
  pso_background->click();
  if(!Check(page.HasChanges() && Read(engine)==original &&
      pso_background->isChecked(),"background PSO mode is staged")) return false;
  pso_keep->click();
  if(!Check(!page.HasChanges() && pso_keep->isChecked(),
      "background PSO keep clears pending")) return false;
  async_slider->setValue(5);
  if(!Check(page.HasChanges() && async_status->text().contains("6 ms") &&
      Read(engine)==original,"async slider stages a whole millisecond")) return false;
  async_keep->click();
  if(!Check(!page.HasChanges() && async_keep->isChecked() &&
      async_status->text().contains("2.50 ms") &&
      Read(engine)==original,
      "async keep restores decimal detected value without writing")) return false;
  stream_off->click();
  if(!Check(page.HasChanges() && stream_off->isChecked() &&
      Read(engine)==original,"streaming off stages an explicit change")) return false;
  stream_keep->click();
  if(!Check(!page.HasChanges() && stream_keep->isChecked() &&
      Read(engine)==original,"streaming keep restores detected value")) return false;
  level_three->click();
  if(!Check(page.HasChanges() && restore_quality->isHidden()==false &&
      Read(game)==game_original,
      "unusual scalability is staged only after explicit selection")) return false;
  restore_quality->click();
  if(!Check(!page.HasChanges() && Read(game)==game_original &&
      unusual_quality->text().contains(QString::fromUtf8("Nivel 4 detectado")),
      "unusual scalability can be reverted without rewriting")) return false;
  grass->setValue(1);
  if(!Check(page.HasChanges() && !grass_undo->isHidden() &&
      Read(engine)==original,"grass slider stages only")) return false;
  grass_undo->click();
  if(!Check(!page.HasChanges() && grass->value()==2 && grass_undo->isHidden(),
      "grass revert preserves detected value")) return false;
  mip->setValue(0);
  if(!Check(page.HasChanges() && !mip_undo->isHidden() &&
      Read(engine)==original,"MipBias slider stages without writing")) return false;
  mip_undo->click();
  if(!Check(!page.HasChanges() && mip_status->text().contains("4") &&
      mip_undo->isHidden(),"MipBias revert preserves detected value")) return false;
  foliage->setValue(1);
  if(!Check(page.HasChanges() && !foliage_undo->isHidden() &&
      Read(engine)==original,"foliage slider stages without writing")) return false;
  foliage_undo->click();
  if(!Check(!page.HasChanges() && foliage_status->text().contains("62%"),
      "foliage revert preserves nonstandard percentage")) return false;
  aa_taa->click();
  if(!Check(page.HasChanges() && aa_taa->isChecked() && Read(engine)==original,
      "antialiasing choice is staged without writes")) return false;
  aa_keep->click();
  if(!Check(!page.HasChanges() && aa_keep->isChecked(),
      "antialiasing keep restores nonwriting state")) return false;
  pool->setValue(3);
  if(!Check(page.HasChanges() && pool_status->text().contains("2048 MB") &&
      page.Preview(preview,&error) && Read(engine)==original,
      "advanced pool slider only stages")) return false;
  pool_undo->click();
  if(!Check(!page.HasChanges() && pool->value()==2 &&
      pool_status->text().contains("1536 MB") && Read(engine)==original,
      "memory revert restores detected pool without writing")) return false;
  pool->setValue(3);
  pool->setValue(2);
  if(!Check(page.Apply(&error) && Read(engine).contains("r.Streaming.PoolSize=1024") &&
      Read(engine).contains("r.MaxAnisotropy=3") &&
      Read(engine).contains("[Core.Log]\r\nGlobal=Error\r\n") &&
      Read(engine).contains("s.AsyncLoadingTimeLimit=2.5") &&
      Read(engine).contains("r.Streaming.LimitPoolSizeToVRAM=1") &&
      Read(engine).contains("Unrelated=Keep"),"advanced explicit pool edit")) return false;
  if(!Check(!page.HasChanges() && pool->value()==2 && pool_undo->isHidden() &&
      pool_status->text().contains("1024 MB"),
      "memory card detects saved pool for subsequent edits")) return false;
  pool->setValue(3);
  pool_undo->click();
  if(!Check(!page.HasChanges() && Read(engine).contains("r.Streaming.PoolSize=1024"),
      "memory revert after apply uses updated pool baseline")) return false;
  async_slider->setValue(4);
  async_keep->click();
  if(!Check(!page.HasChanges() &&
      async_status->text().contains("2.50 ms") &&
      Read(engine).contains("s.AsyncLoadingTimeLimit=2.5"),
      "async keep after apply uses refreshed baseline")) return false;
  if(!Check(page.Restore(&error) && Read(engine)==original &&
      Read(game)==game_original,"advanced original bytes restored")) return false;
  anisotropy->setValue(4);
  fog_grid->setValue(3);
  detail_level->setValue(0);
  tonemapper->setValue(0);
  if(!Check(page.Apply(&error) && !page.HasChanges() &&
      Read(engine).contains("r.MaxAnisotropy=16") &&
      Read(engine).contains("r.VolumetricFog.GridPixelSize=64") &&
      Read(engine).contains("r.DetailMode=0") &&
      Read(engine).contains("r.Tonemapper.Quality=0") &&
      page.Restore(&error) && Read(engine)==original,
      "four converted sliders apply and restore original bytes")) return false;
  return true;
}
bool LoggingAndPSOApply() {
  QTemporaryDir directory;
  if(!Check(directory.isValid(),"logging temporary directory")) return false;
  const QString config=directory.path()+"/Saved/Config/WindowsNoEditor";
  if(!Check(QDir().mkpath(config),"logging config directory")) return false;
  const QString engine=config+"/Engine.ini";
  const QByteArray original("[SystemSettings]\r\n"
    "r.ShaderPipelineCache.StartupMode=3\r\n"
    "Unrelated=Keep\r\n"
    "[Core.Log]\r\nGlobal=Error\r\n");
  if(!Check(Write(engine,original),"logging fixture")) return false;
  ueopt::ScanResult scan;
  scan.engine.generation=ueopt::UnrealGeneration::UE4;
  ueopt::Config entry;
  entry.path=std::filesystem::path(engine.toStdWString());
  entry.category="Engine.ini";
  entry.source="LocalAppData";
  scan.configs.push_back(entry);
  QtModernPage page(scan);
  auto* log_warning=page.findChild<QPushButton*>("logging-2");
  auto* log_keep=page.findChild<QPushButton*>("logging-keep");
  auto* log_status=page.findChild<QLabel*>("logging-status");
  auto* pso_background=page.findChild<QPushButton*>(
    "memory-r.ShaderPipelineCache.StartupMode-2");
  auto* pso_keep=page.findChild<QPushButton*>(
    "memory-r.ShaderPipelineCache.StartupMode-keep");
  auto* absent_pool=page.findChild<QSlider*>("memory-slider-r.Streaming.PoolSize");
  auto* absent_pool_undo=page.findChild<QPushButton*>(
    "memory-r.Streaming.PoolSize-undo");
  auto* absent_pool_status=page.findChild<QLabel*>(
    "memory-status-r.Streaming.PoolSize");
  if(!Check(log_warning && log_keep && log_status && pso_background && pso_keep &&
      absent_pool && absent_pool_undo && absent_pool_status &&
      absent_pool_undo->isHidden() &&
      absent_pool_status->text().contains("Sin valor detectado") &&
      !page.HasChanges() && Read(engine)==original,
      "logging fixture is read only")) return false;
  absent_pool->setValue(1);
  std::string absent_preview,absent_error;
  if(!Check(page.HasChanges() && !absent_pool_undo->isHidden(),
      "missing texture pool slider stages a value")) return false;
  if(!Check(page.Preview(absent_preview,&absent_error),
      "missing texture pool slider preview succeeds")) {
    std::cerr<<absent_error<<"\n";
    return false;
  }
  if(!Check(absent_preview.find("r.streaming.poolsize")!=std::string::npos &&
      Read(engine)==original,
      "missing texture pool is never inserted until explicit apply")) return false;
  absent_pool_undo->click();
  if(!Check(!page.HasChanges() && absent_pool->value()==0 &&
      absent_pool_undo->isHidden() && Read(engine)==original,
      "missing texture pool reverts without writing")) return false;
  log_warning->click();
  std::string preview,error;
  if(!Check(page.HasChanges() && page.Preview(preview,&error) &&
      Read(engine)==original && preview.find("Warning")!=std::string::npos,
      "logging explicit preview")) return false;
  if(!Check(page.Apply(&error) &&
      Read(engine).contains("Global=Warning") &&
      !page.HasChanges() && log_keep->isChecked() &&
      log_status->text().contains(QString::fromUtf8("Advertencias")),
      "logging explicit apply and refreshed baseline")) return false;
  pso_background->click();
  if(!Check(page.HasChanges() && Read(engine).contains("StartupMode=3"),
      "PSO option stages separately")) return false;
  if(!Check(page.Apply(&error) &&
      Read(engine).contains("StartupMode=2") &&
      Read(engine).contains("Global=Warning") &&
      pso_keep->isChecked() && !page.HasChanges(),
      "PSO option applies without rewriting logging")) return false;
  if(!Check(page.Restore(&error) && Read(engine)==original,
      "logging and PSO backup restore original bytes")) return false;
  return true;
}
bool ShaderAsyncBundle() {
  QTemporaryDir directory;
  if(!Check(directory.isValid(),"shader async temporary directory"))return false;
  const QString config=directory.path()+"/Saved/Config/WindowsNoEditor";
  if(!Check(QDir().mkpath(config),"shader async config directory"))return false;
  const QString engine=config+"/Engine.ini";
  const QByteArray original=QByteArray("\xef\xbb\xbf")
    +"[SystemSettings]\r\n"
     "r.AsyncPipelineCompile=0 ; preserve comment\r\n"
     "r.ShaderPipelineCache.Enabled=0\r\n"
     "r.ShaderPipelineCache.StartupMode=3\r\n"
     "Unrelated=Keep\r\n"
     "[DevOptions.Shaders]\r\n"
     "bAllowAsynchronousShaderCompiling=False\r\n"
     "bAllowCompilingThroughWorkers=False\r\n"
     "[ConsoleVariables]\r\n"
     "r.AsyncPipelineCompile=0\r\n"
     "r.ShaderPipelineCache.Enabled=0\r\n"
     "r.ShaderPipelineCache.StartupMode=0\r\n"
     "OtherSetting=unchanged\r\n";
  if(!Check(Write(engine,original),"shader async fixture"))return false;
  ueopt::ScanResult scan;
  scan.engine.generation=ueopt::UnrealGeneration::UE4;
  ueopt::Config config_entry;
  config_entry.path=std::filesystem::path(engine.toStdWString());
  config_entry.category="Engine.ini";
  config_entry.source="LocalAppData";
  scan.configs.push_back(config_entry);
  QtModernPage page(scan);
  auto* async=page.findChild<QPushButton*>("shader-async-bundle");
  auto* status=page.findChild<QLabel*>("shader-async-status");
  auto* cache=page.findChild<QtSwitch*>("pso-cache-switch");
  auto* background=page.findChild<QPushButton*>(
    "memory-r.ShaderPipelineCache.StartupMode-2");
  auto* keep=page.findChild<QPushButton*>(
    "memory-r.ShaderPipelineCache.StartupMode-keep");
  if(!Check(async && status && cache && background && keep &&
      !async->isChecked() && keep->isChecked() && !page.HasChanges() &&
      Read(engine)==original,"shader async initial values are read only"))return false;

  async->click();
  std::string preview,error;
  if(!Check(async->isChecked() && cache->isChecked() &&
      background->isChecked() && page.HasChanges() &&
      page.Preview(preview,&error) && Read(engine)==original &&
      preview.find("r.asyncpipelinecompile")!=std::string::npos &&
      preview.find("ballowasynchronousshadercompiling")!=std::string::npos &&
      preview.find("ballowcompilingthroughworkers")!=std::string::npos &&
      preview.find("r.shaderpipelinecache.enabled")!=std::string::npos &&
      preview.find("r.shaderpipelinecache.startupmode")!=std::string::npos,
      "shader async stages five options without disk writes"))return false;
  async->click();
  if(!Check(!async->isChecked() && !page.HasChanges() &&
      !cache->isChecked() && keep->isChecked() && Read(engine)==original,
      "shader async toggle cancels all pending batch changes"))return false;

  background->click();
  if(!Check(page.HasChanges(),"previous manual PSO selection stages"))return false;
  async->click();
  async->click();
  if(!Check(!page.findChild<QPushButton*>("shader-async-bundle")->isChecked() &&
      page.HasChanges() && background->isChecked() && Read(engine)==original,
      "cancel batch preserves previously staged PSO selection"))return false;
  keep->click();
  if(!Check(!page.HasChanges(),"manual PSO selection reverts"))return false;

  async->click();
  keep->click();
  if(!Check(!async->isChecked() && !cache->isChecked() &&
      keep->isChecked() && !page.HasChanges() && Read(engine)==original,
      "manual PSO Keep cancels the shader batch without writing"))return false;

  async->click();
  if(!Check(page.Apply(&error) && !page.HasChanges() && !async->isChecked(),
      "shader async explicit apply and UI synchronization"))return false;
  const auto updated=Read(engine);
  if(!Check(updated.startsWith("\xef\xbb\xbf") &&
      updated.contains("r.AsyncPipelineCompile=1 ; preserve comment\r\n") &&
      updated.contains("r.ShaderPipelineCache.Enabled=1\r\n") &&
      updated.contains("r.ShaderPipelineCache.StartupMode=2\r\n") &&
      updated.contains("bAllowAsynchronousShaderCompiling=True\r\n") &&
      updated.contains("bAllowCompilingThroughWorkers=True\r\n") &&
      updated.contains("[ConsoleVariables]\r\nr.AsyncPipelineCompile=1\r\n") &&
      updated.contains("OtherSetting=unchanged\r\n") &&
      updated.contains("Unrelated=Keep\r\n") &&
      !updated.contains("r.AsyncPipelineCompile=0") &&
      Read(engine+".ueoptimizer.bak")==original,
      "shader async writes five settings, updates overrides and preserves backup"))return false;
  if(!Check(page.Restore(&error) && Read(engine)==original,
      "shader async restore recovers original bytes"))return false;
  const QString alternate=directory.path()+"/Other/Saved/Config/Windows/Engine.ini";
  if(!Check(QDir().mkpath(QFileInfo(alternate).absolutePath()),
      "shader async absent-section directory"))return false;
  const QByteArray minimal("[SystemSettings]\r\nCustom=Preserved\r\n");
  if(!Check(Write(alternate,minimal),"shader async absent-section fixture"))return false;
  scan.configs.front().path=std::filesystem::path(alternate.toStdWString());
  QtModernPage absent_page(scan);
  auto* absent_button=absent_page.findChild<QPushButton*>("shader-async-bundle");
  if(!Check(absent_button && !absent_page.HasChanges() &&
      Read(alternate)==minimal,"shader async missing keys stay absent until selected"))
    return false;
  absent_button->click();
  if(!Check(absent_page.Preview(preview,&error) && Read(alternate)==minimal &&
      absent_page.Apply(&error) &&
      Read(alternate).contains("[DevOptions.Shaders]\r\n") &&
      Read(alternate).contains("bAllowAsynchronousShaderCompiling=True\r\n") &&
      Read(alternate).contains("bAllowCompilingThroughWorkers=True\r\n") &&
      Read(alternate).contains("r.AsyncPipelineCompile=1\r\n") &&
      Read(alternate).contains("Custom=Preserved\r\n") &&
      absent_page.Restore(&error) && Read(alternate)==minimal,
      "shader async can add missing section and restore byte-exact original"))return false;
  return true;
}
bool GpuCrashDiagnosticsBundle() {
  QTemporaryDir directory;
  if(!Check(directory.isValid(),"GPU crash temporary directory"))return false;
  const QString config=directory.path()+"/Saved/Config/WindowsNoEditor";
  if(!Check(QDir().mkpath(config),"GPU crash config directory"))return false;
  const QString engine=config+"/Engine.ini";
  const QByteArray original=QByteArray("\xef\xbb\xbf")
    +"[SystemSettings]\r\n"
     "r.GPUCrash.Collectionenable=1 ; original comment\r\n"
     "r.GPUCrash.DataDepth=4\r\n"
     "r.GPUCrashDebugging.Aftermath.Callstack=1\r\n"
     "r.GPUCrashDebugging.Aftermath.Enabled=1\r\n"
     "r.GPUCrashDebugging.Aftermath.Markers=1\r\n"
     "r.GPUCrashDebugging=1\r\n"
     "r.GPUCrashDump=1\r\n"
     "Custom=Keep\r\n"
     "[/Script/Engine.RendererSettings]\r\n"
     "r.GPUCrashDebugging.Aftermath.Enabled=0\r\n"
     "RendererCustom=Unchanged\r\n"
     "[ConsoleVariables]\r\n"
     "r.GPUCrashDump=0\r\n"
     "r.GPUCrashDebugging=1\r\n"
     "ConsoleCustom=Unchanged\r\n";
  if(!Check(Write(engine,original),"GPU crash fixture"))return false;
  ueopt::ScanResult scan;
  scan.engine.generation=ueopt::UnrealGeneration::UE4;
  ueopt::Config entry;
  entry.path=std::filesystem::path(engine.toStdWString());
  entry.category="Engine.ini";
  entry.source="LocalAppData";
  scan.configs.push_back(entry);
  QtModernPage page(scan);
  auto* crash=page.findChild<QPushButton*>("gpu-crash-disable");
  auto* crash_status=page.findChild<QLabel*>("gpu-crash-status");
  auto* async=page.findChild<QPushButton*>("shader-async-bundle");
  if(!Check(crash && crash_status && async &&
      crash->isCheckable() && !crash->isChecked() &&
      crash_status->text().contains("7 de 7") &&
      crash_status->text().contains("desactivados: 2") &&
      !page.HasChanges() && Read(engine)==original,
      "GPU crash read-only detection and separate button"))return false;
  crash->click();
  std::string preview,error;
  if(!Check(crash->isChecked() && page.HasChanges() &&
      crash_status->text().contains("Pendiente") &&
      page.Preview(preview,&error) && Read(engine)==original &&
      preview.find("r.gpucrash.collectionenable")!=std::string::npos &&
      preview.find("r.gpucrash.datadepth")!=std::string::npos &&
      preview.find("r.gpucrashdebugging.aftermath.callstack")!=std::string::npos &&
      preview.find("r.gpucrashdebugging.aftermath.enabled")!=std::string::npos &&
      preview.find("r.gpucrashdebugging.aftermath.markers")!=std::string::npos &&
      preview.find("r.gpucrashdebugging")!=std::string::npos &&
      preview.find("r.gpucrashdump")!=std::string::npos,
      "GPU crash stages all seven zero values without writing"))return false;
  crash->click();
  if(!Check(!crash->isChecked() && !page.HasChanges() &&
      Read(engine)==original,"GPU crash deselection keeps original bytes"))
    return false;
  async->click();
  crash->click();
  crash->click();
  if(!Check(page.HasChanges() && async->isChecked() &&
      !crash->isChecked() && Read(engine)==original,
      "GPU crash cancellation preserves independent shader async changes"))
    return false;
  async->click();
  if(!Check(!page.HasChanges(),"both shader and crash controls revert"))
    return false;

  crash->click();
  if(!Check(page.Apply(&error) && !page.HasChanges() &&
      !crash->isChecked() && Read(engine)!=original &&
      crash_status->text().contains("desactivados: 7"),
      "GPU crash apply and detected values synchronized"))return false;
  const auto updated=Read(engine);
  const QByteArray keys[]{
    "r.GPUCrash.Collectionenable=0 ; original comment\r\n",
    "r.GPUCrash.DataDepth=0\r\n",
    "r.GPUCrashDebugging.Aftermath.Callstack=0\r\n",
    "r.GPUCrashDebugging.Aftermath.Enabled=0\r\n",
    "r.GPUCrashDebugging.Aftermath.Markers=0\r\n",
    "r.GPUCrashDebugging=0\r\n",
    "r.GPUCrashDump=0\r\n"
  };
  bool all_present=true;
  for(const auto& key:keys)all_present=all_present && updated.contains(key);
  if(!Check(all_present && updated.startsWith("\xef\xbb\xbf") &&
      updated.contains("RendererCustom=Unchanged\r\n") &&
      updated.contains("ConsoleCustom=Unchanged\r\n") &&
      updated.contains("Custom=Keep\r\n") &&
      !updated.contains("r.GPUCrashDebugging=1") &&
      updated.contains("[ConsoleVariables]\r\nr.GPUCrashDump=0\r\n") &&
      Read(engine+".ueoptimizer.bak")==original,
      "GPU crash writes seven keys, matches existing overrides and preserves backup"))
    return false;
  if(!Check(page.Restore(&error) && Read(engine)==original,
      "GPU crash original restored byte for byte"))return false;

  const QString alternate=directory.path()+"/Other/Saved/Config/Windows/Engine.ini";
  if(!Check(QDir().mkpath(QFileInfo(alternate).absolutePath()),
      "GPU crash absent-section directory"))return false;
  const QByteArray minimal("[SystemSettings]\nUnrelated=Keep\n");
  if(!Check(Write(alternate,minimal),"GPU crash absent-key fixture"))return false;
  scan.configs.front().path=std::filesystem::path(alternate.toStdWString());
  QtModernPage absent_page(scan);
  auto* absent_button=absent_page.findChild<QPushButton*>("gpu-crash-disable");
  auto* absent_status=absent_page.findChild<QLabel*>("gpu-crash-status");
  if(!Check(absent_button && absent_status &&
      absent_status->text().contains("0 de 7") && !absent_page.HasChanges() &&
      Read(alternate)==minimal,"GPU crash absent keys remain untouched"))
    return false;
  absent_button->click();
  if(!Check(absent_page.Preview(preview,&error) && Read(alternate)==minimal &&
      absent_page.Apply(&error) &&
      Read(alternate).contains("r.GPUCrash.Collectionenable=0\n") &&
      Read(alternate).contains("r.GPUCrashDump=0\n") &&
      Read(alternate).contains("Unrelated=Keep\n") &&
      !Read(alternate).contains("[ConsoleVariables]") &&
      absent_page.Restore(&error) && Read(alternate)==minimal,
      "GPU crash adds selected missing keys without extra sections, then restores"))
    return false;
  return true;
}
bool ParallelExperimentalBundle() {
  QTemporaryDir directory;
  if(!Check(directory.isValid(),"parallel temporary directory"))return false;
  const QString config=directory.path()+"/Saved/Config/WindowsNoEditor";
  if(!Check(QDir().mkpath(config),"parallel config directory"))return false;
  const QString engine=config+"/Engine.ini";
  const QByteArray original=QByteArray("\xef\xbb\xbf")
    +"[SystemSettings]\r\n"
     "r.ParallelAnimationCacheConversion=0 ; original comment\r\n"
     "r.ParallelRendering=0\r\n"
     "Unrelated=Keep\r\n"
     "[/Script/Engine.RendererSettings]\r\n"
     "r.ParallelRendering=0\r\n"
     "RendererCustom=Unchanged\r\n"
     "[ConsoleVariables]\r\n"
     "r.ParallelRendering=0\r\n"
     "r.ParallelZPrepass=0\r\n"
     "ConsoleCustom=Unchanged\r\n";
  if(!Check(Write(engine,original),"parallel fixture"))return false;
  ueopt::ScanResult scan;
  scan.engine.generation=ueopt::UnrealGeneration::UE4;
  ueopt::Config entry;
  entry.path=std::filesystem::path(engine.toStdWString());
  entry.category="Engine.ini";
  entry.source="LocalAppData";
  scan.configs.push_back(entry);
  QtModernPage page(scan);
  auto* parallel=page.findChild<QPushButton*>("parallel-experimental");
  auto* status=page.findChild<QLabel*>("parallel-experimental-status");
  auto* shader=page.findChild<QPushButton*>("shader-async-bundle");
  auto* gpu=page.findChild<QPushButton*>("gpu-crash-disable");
  if(!Check(ueopt::kParallelExperimentalCount==64 && parallel && status &&
      shader && gpu && parallel->isCheckable() && !parallel->isChecked() &&
      status->text().contains("3 de 64") &&
      status->text().contains("con valor 1: 0") &&
      !page.HasChanges() && Read(engine)==original,
      "parallel detects existing keys without enabling them"))return false;

  parallel->click();
  std::string preview,error;
  if(!Check(parallel->isChecked() && page.HasChanges() &&
      status->text().contains("64 opciones") &&
      page.Preview(preview,&error) && Read(engine)==original &&
      preview.find("r.parallelanimationcacheconversion")!=std::string::npos &&
      preview.find("r.parallelzprepass")!=std::string::npos,
      "parallel stages 64 keys without modifying the INI"))return false;
  parallel->click();
  if(!Check(!parallel->isChecked() && !page.HasChanges() &&
      Read(engine)==original,
      "parallel toggle cancels pending changes"))return false;

  shader->click();
  gpu->click();
  parallel->click();
  parallel->click();
  if(!Check(page.HasChanges() && shader->isChecked() && gpu->isChecked() &&
      !parallel->isChecked() && Read(engine)==original,
      "parallel cancel does not discard shader and GPU changes"))return false;
  shader->click();
  gpu->click();
  if(!Check(!page.HasChanges() && Read(engine)==original,
      "independent experimental bundles can all be cancelled"))return false;

  parallel->click();
  if(!Check(page.Apply(&error) && !page.HasChanges() &&
      !parallel->isChecked() &&
      status->text().contains("64 de 64") &&
      status->text().contains("con valor 1: 64"),
      "parallel apply refreshes all detected values"))return false;
  const QByteArray updated=Read(engine);
  bool all_present=true;
  for(const auto* key:ueopt::kParallelExperimentalKeys)
    all_present=all_present &&
      updated.contains(QByteArray(key)+"=1");
  if(!Check(all_present && updated.startsWith("\xef\xbb\xbf") &&
      updated.contains("r.ParallelAnimationCacheConversion=1 ; original comment\r\n") &&
      updated.contains("[/Script/Engine.RendererSettings]\r\nr.ParallelRendering=1\r\n") &&
      updated.contains("[ConsoleVariables]\r\nr.ParallelRendering=1\r\n") &&
      updated.contains("r.ParallelZPrepass=1\r\n") &&
      updated.contains("Unrelated=Keep\r\n") &&
      updated.contains("RendererCustom=Unchanged\r\n") &&
      updated.contains("ConsoleCustom=Unchanged\r\n") &&
      !updated.contains("r.ParallelRendering=0") &&
      Read(engine+".ueoptimizer.bak")==original,
      "parallel writes exact 64 values and preserves comments, overrides and backup"))
    return false;
  if(!Check(page.Restore(&error) && Read(engine)==original,
      "parallel restore recovers exact original bytes"))return false;

  const QString alternate=directory.path()+"/Other/Saved/Config/Windows/Engine.ini";
  if(!Check(QDir().mkpath(QFileInfo(alternate).absolutePath()),
      "parallel absent-key directory"))return false;
  const QByteArray minimal("[SystemSettings]\nUnrelated=Keep\n");
  if(!Check(Write(alternate,minimal),"parallel absent-key fixture"))return false;
  scan.configs.front().path=std::filesystem::path(alternate.toStdWString());
  QtModernPage absent_page(scan);
  auto* absent_button=absent_page.findChild<QPushButton*>("parallel-experimental");
  auto* absent_status=absent_page.findChild<QLabel*>("parallel-experimental-status");
  if(!Check(absent_button && absent_status &&
      absent_status->text().contains("0 de 64") &&
      !absent_page.HasChanges() && Read(alternate)==minimal,
      "parallel missing keys remain untouched on load"))return false;
  absent_button->click();
  if(!Check(absent_page.Preview(preview,&error) &&
      Read(alternate)==minimal && absent_page.Apply(&error),
      "parallel missing keys are only written on Apply"))return false;
  const QByteArray written=Read(alternate);
  bool all_added=true;
  for(const auto* key:ueopt::kParallelExperimentalKeys)
    all_added=all_added && written.contains(QByteArray(key)+"=1\n");
  if(!Check(all_added &&
      written.contains("Unrelated=Keep\n") &&
      !written.contains("[ConsoleVariables]") &&
      !written.contains("[/Script/Engine.RendererSettings]") &&
      absent_page.Restore(&error) && Read(alternate)==minimal,
      "parallel adds all 64 keys without extra sections and restores original"))
    return false;
  return true;
}
bool UE3() {
  QTemporaryDir directory;
  if(!Check(directory.isValid(),"UE3 temporary directory")) return false;
  const QString config=directory.path()+"/Config";
  if(!Check(QDir().mkpath(config),"UE3 config directory")) return false;
  const QString path=config+"/OLSystemSettings.ini";
  const QByteArray original("[SystemSettings]\r\n"
                            "DynamicShadows=True\r\n"
                            "MotionBlur=True\r\n"
                            "Bloom=True\r\n"
                            "ResX=1280\r\nResY=720\r\n"
                            "Unrelated=Preserve\r\n");
  if(!Check(Write(path,original),"UE3 fixture")) return false;
  ueopt::ScanResult scan;
  scan.engine.generation=ueopt::UnrealGeneration::UE3;
  ueopt::Config config_file;
  config_file.path=std::filesystem::path(path.toStdWString());
  config_file.category="UE3 SystemSettings";
  config_file.source="Seleccion manual";
  scan.configs.push_back(config_file);
  QtUE3Page page(scan);
  if(!Check(!page.HasChanges(),"UE3 initial state is read-only")) return false;
  auto* shadows=page.findChild<QtSwitch*>("ue3-toggle-0");
  if(!Check(shadows && shadows->isChecked(),"UE3 dynamic shadows detected")) return false;
  shadows->setChecked(false);
  std::string plan,error;
  if(!Check(page.HasChanges() && page.Preview(plan,&error),"UE3 preview")) return false;
  if(!Check(Read(path)==original,"UE3 preview leaves INI untouched")) return false;
  if(!Check(page.Apply(&error),"UE3 apply")) {
    std::cerr<<error<<"\n";
    return false;
  }
  ueopt::UE3Values result;
  ueopt::UE3Presence available;
  if(!Check(ueopt::LoadUE3Settings(std::filesystem::path(path.toStdWString()),
    result,&error,&available) && result[0]==0,"UE3 toggle saved")) return false;
  if(!Check(Read(path).contains("Unrelated=Preserve"),"UE3 other keys preserved"))
    return false;
  shadows->setChecked(true);
  if(!Check(page.HasChanges() && page.Apply(&error),
            "UE3 second edit after saving")) return false;
  if(!Check(ueopt::LoadUE3Settings(std::filesystem::path(path.toStdWString()),
      result,&error,&available) && result[0]==1,
      "UE3 toggle follows newly saved value")) return false;
  if(!Check(page.Restore(&error) && Read(path)==original,
            "UE3 original backup restored")) return false;
  return true;
}
bool UE3Parity() {
  QTemporaryDir directory;
  if(!Check(directory.isValid(),"UE3 parity temporary directory")) return false;
  const QString config=directory.path()+"/Config";
  if(!Check(QDir().mkpath(config),"UE3 parity config directory")) return false;
  const QString path=config+"/OLSystemSettings.ini";
  const QByteArray original("[SystemSettings]\r\n"
    "DynamicShadows=True\r\n"
    "DynamicLights=True\r\n"
    "ScreenPercentage=83\r\n"
    "MaxAnisotropy=8\r\n"
    "ResX=1280\r\nResY=720\r\nFullscreen=True\r\n"
    "ParticleLODBias=1\r\n"
    "DetailMode=2\r\n"
    "MaxDrawDistanceScale=1.125000 ; keep comment\r\n"
    "MaxShadowResolution=768\r\n"
    "MaxWholeSceneDominantShadowResolution=2048\r\n"
    "AllowRadialBlur=True\r\n"
    "bAllowDetailShadows=True\r\n"
    "bDrawDynamicPrimitives=True ; preserve uneditable setting\r\n"
    "bAllowTranslucency=True\r\n"
    "bAllowParticleShadows=True\r\n"
    "CompositeDynamicLights=True\r\n"
    "AdvancedDepthOfField=True\r\n"
    "bAllowPostProcessing=True\r\n"
    "FilteredDistortion=True\r\n"
    "TEXTUREGROUP_World=(MinLODSize=1,MaxLODSize=4096,LODBias=0)\r\n"
    "TEXTUREGROUP_UI=(MinLODSize=1,MaxLODSize=2048,LODBias=0)\r\n"
    "[SystemSettingsBucket3]\r\n"
    "TEXTUREGROUP_Cinematic=(MinLODSize=1,MaxLODSize=1024,LODBias=0)\r\n"
    "[Other]\r\nKeep=Untouched\r\n");
  if(!Check(Write(path,original),"UE3 parity fixture")) return false;
  ueopt::ScanResult scan;
  scan.engine.generation=ueopt::UnrealGeneration::UE3;
  ueopt::Config entry;
  entry.path=std::filesystem::path(path.toStdWString());
  entry.category="UE3 SystemSettings";
  entry.source="Seleccion manual";
  scan.configs.push_back(entry);
  QtUE3Page page(scan);
  if(!Check(!page.HasChanges() && Read(path)==original,
      "UE3 parity opening is read-only")) return false;
  for(QSlider* slider:page.findChildren<QSlider*>())
    if(!Check(dynamic_cast<QtJumpSlider*>(slider)!=nullptr,
              "All UE3 sliders must support direct click and ignore wheel"))
      return false;
  if(!qgetenv("UEOPT_QT_CAPTURE_UE3").isEmpty()) {
    QFile theme(":/ueopt/qt-theme.qss");
    if(theme.open(QIODevice::ReadOnly))
      static_cast<QApplication*>(QApplication::instance())->setStyleSheet(
        QString::fromUtf8(theme.readAll()));
    page.resize(1150,960);
    page.show();
    QApplication::processEvents();
    QFrame* graphics_card=nullptr;
    for(auto* card:page.findChildren<QFrame*>("card"))
      if(card->property("ue3Section").toString()=="graphics")
        graphics_card=card;
    if(!Check(graphics_card &&
      graphics_card->grab(QRect(0,0,graphics_card->width(),
        std::min(1450,graphics_card->height()))).save(
          QString::fromLocal8Bit(qgetenv("UEOPT_QT_CAPTURE_UE3"))),
        "UE3 graphics card visual capture")) return false;
    page.hide();
  }
  for(int index:{6,7,10,12,14,21,22,23,24}) {
    if(!Check(page.findChild<QSlider*>("ue3-slider-"+QString::number(index)) &&
        page.findChild<QLabel*>("ue3-slider-value-"+QString::number(index)) &&
        page.findChild<QPushButton*>("ue3-slider-keep-"+QString::number(index)),
        "UE3 RmlUi slider controls exist")) return false;
  }
  auto* distance=page.findChild<QSlider*>("ue3-slider-22");
  auto* distance_status=page.findChild<QLabel*>("ue3-slider-value-22");
  auto* distance_keep=page.findChild<QPushButton*>("ue3-slider-keep-22");
  auto* lod=page.findChild<QSlider*>("ue3-slider-12");
  auto* lod_status=page.findChild<QLabel*>("ue3-slider-value-12");
  auto* lod_keep=page.findChild<QPushButton*>("ue3-slider-keep-12");
  auto* internal=page.findChild<QSlider*>("ue3-slider-6");
  auto* internal_keep=page.findChild<QPushButton*>("ue3-slider-keep-6");
  auto* output=page.findChild<QSlider*>("ue3-slider-10");
  auto* output_keep=page.findChild<QPushButton*>("ue3-slider-keep-10");
  auto* width=page.findChild<QSpinBox*>("ue3-res-width");
  auto* height=page.findChild<QSpinBox*>("ue3-res-height");
  auto* res_apply=page.findChild<QPushButton*>("ue3-res-apply");
  auto* custom_resolution=page.findChild<QFrame*>("ue3CustomResolution");
  auto* extra=page.findChild<QtSwitch*>("ue3-toggle-25");
  auto* extra_keep=page.findChild<QPushButton*>("ue3-extra-keep-25");
  for(int i=35;i<=41;++i) {
    if(!Check(page.findChild<QtSwitch*>("ue3-toggle-"+QString::number(i)) &&
              page.findChild<QPushButton*>("ue3-extra-keep-"+QString::number(i)),
              "New UE3 optional boolean controls must appear when present"))
      return false;
  }
  if(!Check(!page.findChild<QtSwitch*>("ue3-toggle-42"),
            "Removed bDrawDynamicPrimitives control must not be present"))
    return false;
  if(!Check(distance_status->text().contains("1.125x") &&
      lod_status->text().contains(QString::fromUtf8("Mixto")) &&
      lod_status->text().contains("3") &&
      distance_keep->isHidden() && lod_keep->isHidden() &&
      extra && extra_keep && extra_keep->isHidden() &&
      page.findChild<QtSwitch*>("ue3-toggle-12") &&
      !page.findChild<QtSwitch*>("ue3-toggle-26") &&
      width && height && res_apply && custom_resolution,
      "UE3 mixed LOD, values and optional effects detected")) return false;
  page.resize(1100,960);
  page.show();
  QApplication::processEvents();
  const bool compact_resolution=width->parentWidget()==custom_resolution &&
    height->parentWidget()==custom_resolution &&
    res_apply->parentWidget()==custom_resolution &&
    width->width()>=100 && height->width()==width->width() &&
    height->x()-width->geometry().right()<50 &&
    res_apply->x()-height->geometry().right()<50 &&
    res_apply->geometry().right()<custom_resolution->width()-16 &&
    internal->height()>=30 && output->height()>=30;
  page.resize(780,960);
  QApplication::processEvents();
  const bool narrow_resolution=page.width()==780 &&
    custom_resolution->geometry().right()<=page.width() &&
    res_apply->geometry().right()<custom_resolution->width()-16;
  page.hide();
  if(!Check(compact_resolution,
      "UE3 custom resolution remains grouped and slider handles fit")) return false;
  if(!Check(narrow_resolution,
      "UE3 custom resolution fits the minimum window width")) return false;
  output->setValue(86);
  if(!Check(page.HasChanges() && width->value()==1920 && height->value()==1080,
      "UE3 output slider changes both dimensions")) return false;
  output_keep->click();
  if(!Check(!page.HasChanges() && width->value()==1280 && height->value()==720,
      "UE3 output keep returns original resolution")) return false;
  internal->setValue(30);
  if(!Check(page.HasChanges(),"UE3 internal resolution slider staged")) return false;
  internal_keep->click();
  if(!Check(!page.HasChanges(),"UE3 internal slider reverted")) return false;
  extra->setChecked(false);
  if(!Check(page.HasChanges() && !extra_keep->isHidden(),
      "UE3 experimental switch staged")) return false;
  extra_keep->click();
  if(!Check(!page.HasChanges() && extra->isChecked(),
      "UE3 experimental keep clears pending")) return false;
  auto* advanced=page.findChild<QtSwitch*>("ue3-toggle-35");
  auto* advanced_keep=page.findChild<QPushButton*>("ue3-extra-keep-35");
  advanced->setChecked(false);
  if(!Check(page.HasChanges() && !advanced_keep->isHidden() &&
            Read(path)==original,"New UE3 switch stages without writing"))return false;
  advanced_keep->click();
  if(!Check(!page.HasChanges() && advanced->isChecked() &&
            Read(path)==original,"New UE3 switch Conservar clears pending"))return false;
  lod->setValue(25);
  if(!Check(page.HasChanges() && lod_status->text().contains("256") &&
      Read(path)==original,"UE3 global texture limit staged without writing")) return false;
  lod_keep->click();
  if(!Check(!page.HasChanges() &&
      lod_status->text().contains(QString::fromUtf8("Mixto")),
      "UE3 global texture limit returns to mixed detected state")) return false;
  distance->setValue(0);
  std::string preview,error;
  if(!Check(page.HasChanges() && !distance_keep->isHidden() &&
      distance_status->text().contains("0.75") &&
      page.Preview(preview,&error) &&
      preview.find("MaxDrawDistanceScale")!=std::string::npos &&
      Read(path)==original,
      "UE3 draw distance preview preserves file bytes")) return false;
  distance_keep->click();
  if(!Check(!page.HasChanges() && Read(path)==original,
      "UE3 draw distance keep reverts without writing")) return false;
  distance->setValue(0);
  lod->setValue(25);
  if(!Check(page.Preview(preview,&error) &&
      preview.find("3 grupos revisados")!=std::string::npos &&
      Read(path)==original,"UE3 global LOD preview covers all groups")) return false;
  if(!Check(page.Apply(&error) &&
      Read(path).contains("MaxDrawDistanceScale=0.750 ; keep comment") &&
      Read(path).contains("TEXTUREGROUP_UI=(MinLODSize=1,MaxLODSize=256") &&
      Read(path).contains("TEXTUREGROUP_Cinematic=(MinLODSize=1,MaxLODSize=256") &&
      Read(path).contains("bDrawDynamicPrimitives=True ; preserve uneditable setting") &&
      Read(path).contains("DynamicLights=True") &&
      !page.HasChanges(),"UE3 sliders apply with unrelated keys intact")) return false;
  if(!Check(page.Restore(&error) && Read(path)==original,
      "UE3 global LOD and distance backup restores all original bytes")) return false;
  const QByteArray custom("[SystemSettings]\nDynamicShadows=True\n"
                          "ResX=1440\nResY=900\nScreenPercentage=83\n");
  if(!Check(Write(path,custom),"UE3 custom resolution fixture")) return false;
  QtUE3Page custom_page(scan);
  auto* custom_status=custom_page.findChild<QLabel*>("ue3-slider-value-10");
  if(!Check(custom_status && custom_status->text().contains("1440 x 900") &&
      !custom_page.HasChanges() && Read(path)==custom,
      "UE3 custom output resolution displayed without normalization")) return false;
  const QByteArray missing("[SystemSettings]\nDynamicShadows=True\nResX=1440\n");
  if(!Check(Write(path,missing),"UE3 missing resolution fixture")) return false;
  QtUE3Page missing_page(scan);
  if(!Check(!missing_page.findChild<QSlider*>("ue3-slider-10") &&
      !missing_page.HasChanges() && Read(path)==missing,
      "UE3 missing ResY does not create or write a resolution slider")) return false;
  return true;
}
bool UE3RestoreSync() {
  QTemporaryDir directory;
  if(!Check(directory.isValid(),"UE3 restore temporary directory")) return false;
  const QString config=directory.path()+"/Config";
  if(!Check(QDir().mkpath(config),"UE3 restore config directory")) return false;
  const QString path=config+"/OLSystemSettings.ini";
  const QByteArray original("[SystemSettings]\r\n"
    "DynamicShadows=False\r\nMotionBlur=True\r\nBloom=True\r\n"
    "ScreenPercentage=83\r\nMaxAnisotropy=8\r\n"
    "ResX=1280\r\nResY=720\r\nFullscreen=True\r\n"
    "Unrelated=Preserve\r\n");
  if(!Check(Write(path,original),"UE3 restore fixture")) return false;
  ueopt::ScanResult scan;
  scan.engine.generation=ueopt::UnrealGeneration::UE3;
  ueopt::Config file;
  file.path=std::filesystem::path(path.toStdWString());
  file.category="UE3 SystemSettings";
  file.source="Seleccion manual";
  scan.configs.push_back(file);
  QtUE3Page page(scan);
  if(!qgetenv("UEOPT_QT_CAPTURE_UE3_SCREEN").isEmpty()) {
    QFile theme(":/ueopt/qt-theme.qss");
    if(theme.open(QIODevice::ReadOnly))
      static_cast<QApplication*>(QApplication::instance())->setStyleSheet(
        QString::fromUtf8(theme.readAll()));
    page.resize(1100,900);
    page.show();
    QApplication::processEvents();
    QFrame* screen=nullptr;
    for(auto* card:page.findChildren<QFrame*>("card"))
      if(card->property("ue3Section").toString()=="screen")
        screen=card;
    if(!Check(screen && screen->grab().save(QString::fromLocal8Bit(
        qgetenv("UEOPT_QT_CAPTURE_UE3_SCREEN"))),
        "UE3 screen card visual capture")) return false;
    page.hide();
  }
  auto* shadows=page.findChild<QtSwitch*>("ue3-toggle-0");
  auto* fullscreen=page.findChild<QtSwitch*>("ue3-fullscreen");
  auto* fullscreen_keep=page.findChild<QPushButton*>("ue3-fullscreen-keep");
  auto* fullscreen_status=page.findChild<QLabel*>("ue3-fullscreen-status");
  if(!Check(shadows && fullscreen && fullscreen_keep && fullscreen_status &&
      !shadows->isChecked() && fullscreen->isChecked() &&
      fullscreen_keep->isHidden() &&
      fullscreen_status->text().contains(QString::fromUtf8("Detectado: Pantalla completa")) &&
      !page.HasChanges(),"UE3 fullscreen loads original state")) return false;
  fullscreen->setChecked(false);
  if(!Check(page.HasChanges() && !fullscreen_keep->isHidden() &&
      fullscreen_status->text().contains(QString::fromUtf8("Pendiente: Modo ventana")) &&
      Read(path)==original,"UE3 fullscreen edit stages without writing")) return false;
  fullscreen_keep->click();
  if(!Check(!page.HasChanges() && fullscreen->isChecked() &&
      fullscreen_keep->isHidden(),"UE3 fullscreen keep clears pending")) return false;
  for(int round=0;round<2;++round) {
    shadows->setChecked(true);
    fullscreen->setChecked(false);
    std::string preview,error;
    if(!Check(page.HasChanges() && page.Preview(preview,&error) &&
        preview.find("Fullscreen")!=std::string::npos &&
        Read(path)==original,"UE3 edit preview stays read-only")) return false;
    if(!Check(page.Apply(&error) && !page.HasChanges() &&
        shadows->isChecked() && !fullscreen->isChecked() &&
        fullscreen_status->text().contains(QString::fromUtf8("Detectado: Modo ventana")) &&
        Read(path).contains("DynamicShadows=True") &&
        Read(path).contains("Fullscreen=False"),
        "UE3 apply synchronizes fullscreen and switches")) return false;
    if(!Check(page.Restore(&error) && !page.HasChanges() &&
        !shadows->isChecked() && fullscreen->isChecked() &&
        fullscreen_keep->isHidden() &&
        fullscreen_status->text().contains(QString::fromUtf8("Detectado: Pantalla completa")) &&
        Read(path)==original,
        "UE3 restore reloads original state for another edit")) return false;
  }
  QtUE3Page profile_page(scan);
  QPushButton* ultra=nullptr;
  QPushButton* quality=nullptr;
  for(auto* button:profile_page.findChildren<QPushButton*>()) {
    if(button->accessibleName()==QString::fromUtf8("Ultra optimizado"))
      ultra=button;
    if(button->accessibleName()==QString::fromUtf8("Calidad"))
      quality=button;
  }
  if(!Check(ultra && quality,"UE3 visual profile buttons exist")) return false;
  ultra->click();
  std::string preview,error;
  if(!Check(profile_page.HasChanges() && ultra->isChecked() &&
      !quality->isChecked() && profile_page.Preview(preview,&error) &&
      preview.find("MotionBlur")!=std::string::npos &&
      Read(path)==original,"UE3 Ultra stages recognized keys only")) return false;
  quality->click();
  if(!Check(profile_page.HasChanges() && quality->isChecked() &&
      !ultra->isChecked() && profile_page.Preview(preview,&error) &&
      preview.find("ScreenPercentage")!=std::string::npos &&
      Read(path)==original,"UE3 quality profile refreshes pending controls")) return false;
  return true;
}
bool UE3ExternalEdits() {
  const auto trace=[](const char* phase) {
    if(qEnvironmentVariableIsSet("UEOPT_QT_TEST_TRACE"))
      std::cerr<<"UE3ExternalEdits: "<<phase<<"\n";
  };
  trace("begin");
  QTemporaryDir directory;
  if(!Check(directory.isValid(),"UE3 external edit temporary directory")) return false;
  const QString config=directory.path()+"/Config";
  if(!Check(QDir().mkpath(config),"UE3 external edit config directory")) return false;
  const QString path=config+"/OLSystemSettings.ini";
  const QByteArray original("[SystemSettings]\r\n"
    "DynamicShadows=False\r\nMotionBlur=True\r\nScreenPercentage=83\r\n"
    "ResX=1280\r\nResY=720\r\nFullscreen=True\r\n"
    "TEXTUREGROUP_World=(MinLODSize=1,MaxLODSize=4096,LODBias=0)\r\n"
    "[Other]\r\nKeep=External\r\n");
  ueopt::ScanResult scan;
  scan.engine.generation=ueopt::UnrealGeneration::UE3;
  ueopt::Config entry;
  entry.path=std::filesystem::path(path.toStdWString());
  entry.category="UE3 SystemSettings";
  entry.source="Seleccion manual";
  scan.configs.push_back(entry);
  if(!Check(Write(path,original),"UE3 external edit fixture")) return false;
  QtUE3Page page(scan);
  trace("initial page constructed");
  auto* shadows=page.findChild<QtSwitch*>("ue3-toggle-0");
  auto* motion=page.findChild<QtSwitch*>("ue3-toggle-1");
  auto* internal_status=page.findChild<QLabel*>("ue3-slider-value-6");
  if(!Check(shadows && motion && internal_status,
      "UE3 external edit widgets exist")) return false;
  shadows->setChecked(true);
  motion->setChecked(false);
  QByteArray external=original;
  external.replace("DynamicShadows=False\r\n","");
  external.replace("ScreenPercentage=83","ScreenPercentage=92");
  if(!Check(Write(path,external),"UE3 external removal of staged switch")) return false;
  std::string preview,error;
  if(!Check(page.Preview(preview,&error) &&
      preview.find("MotionBlur")!=std::string::npos &&
      preview.find("DynamicShadows")==std::string::npos &&
      !shadows->parentWidget()->isEnabled() && motion->isEnabled() &&
      internal_status->text().contains("92") && page.HasChanges() &&
      Read(path)==external,
      "UE3 preview discards missing switch and refreshes external values")) return false;
  if(!Check(page.Apply(&error) && !page.HasChanges() &&
      !Read(path).contains("DynamicShadows") &&
      Read(path).contains("MotionBlur=False") &&
      Read(path).contains("Keep=External") &&
      Read(path+".ueoptimizer.ue3.bak")==external,
      "UE3 apply preserves external edit and backs up current bytes")) return false;
  trace("first Apply");
  if(!Check(page.Restore(&error) && Read(path)==external &&
      !page.HasChanges(),"UE3 restore returns to external baseline")) return false;
  trace("first Restore");

  motion->setChecked(false);
  auto* fullscreen=page.findChild<QtSwitch*>("ue3-fullscreen");
  auto* fullscreen_status=page.findChild<QLabel*>("ue3-fullscreen-status");
  if(!Check(fullscreen && fullscreen_status,"UE3 fullscreen edit after restore")) return false;
  fullscreen->setChecked(false);
  if(!Check(page.Preview(preview,&error) &&
      preview.find("Fullscreen")!=std::string::npos,
      "UE3 second preview before another external change")) return false;
  QByteArray after_preview=external;
  after_preview.replace("Fullscreen=True\r\n","");
  if(!Check(Write(path,after_preview) && page.Apply(&error) &&
      Read(path).contains("MotionBlur=False") &&
      !Read(path).contains("Fullscreen") &&
      !fullscreen->isEnabled() &&
      fullscreen_status->text().contains("No disponible") &&
      Read(path+".ueoptimizer.ue3.bak")==after_preview,
      "UE3 apply rechecks fullscreen changes after preview")) return false;
  if(!Check(page.Restore(&error) && Read(path)==after_preview,
      "UE3 second restore uses new external baseline")) return false;
  trace("second Restore");

  if(!Check(Write(path,original),"UE3 resolution external fixture")) return false;
  QtUE3Page resolution_page(scan);
  trace("resolution page constructed");
  auto* output=resolution_page.findChild<QSlider*>("ue3-slider-10");
  auto* width=resolution_page.findChild<QSpinBox*>("ue3-res-width");
  auto* height=resolution_page.findChild<QSpinBox*>("ue3-res-height");
  auto* resolution_shadows=resolution_page.findChild<QtSwitch*>("ue3-toggle-0");
  if(!Check(output && width && height && resolution_shadows,
      "UE3 external resolution controls exist")) return false;
  output->setValue(86);
  resolution_shadows->setChecked(true);
  QByteArray without_height=original;
  without_height.replace("ResY=720\r\n","");
  if(!Check(Write(path,without_height) &&
      resolution_page.Preview(preview,&error) &&
      preview.find("ResX")==std::string::npos &&
      preview.find("ResY")==std::string::npos &&
      preview.find("DynamicShadows")!=std::string::npos &&
      !output->isEnabled() && !width->isEnabled() && !height->isEnabled() &&
      height->text().contains("No disponible") && width->value()==1280 &&
      Read(path)==without_height,
      "UE3 missing ResY discards both staged coordinates")) return false;
  if(!Check(resolution_page.Apply(&error) &&
      Read(path).contains("ResX=1280") && !Read(path).contains("ResY=") &&
      Read(path).contains("DynamicShadows=True") &&
      Read(path+".ueoptimizer.ue3.bak")==without_height,
      "UE3 resolution remains incomplete only in external source")) return false;
  if(!Check(resolution_page.Restore(&error) && Read(path)==without_height,
      "UE3 external resolution backup restored before next fixture")) return false;
  trace("resolution restored");

  if(!Check(Write(path,original),"UE3 texture external fixture")) return false;
  QtUE3Page texture_page(scan);
  trace("texture page constructed");
  auto* lod=texture_page.findChild<QSlider*>("ue3-slider-12");
  auto* texture_fullscreen=texture_page.findChild<QtSwitch*>("ue3-fullscreen");
  auto* texture_shadows=texture_page.findChild<QtSwitch*>("ue3-toggle-0");
  if(!Check(lod && texture_fullscreen && texture_shadows,
      "UE3 texture external controls exist")) return false;
  lod->setValue(25);
  texture_fullscreen->setChecked(false);
  texture_shadows->setChecked(true);
  QByteArray without_texture=original;
  without_texture.replace("Fullscreen=True\r\n","");
  without_texture.replace(
    "TEXTUREGROUP_World=(MinLODSize=1,MaxLODSize=4096,LODBias=0)\r\n","");
  if(!Check(Write(path,without_texture) &&
      texture_page.Preview(preview,&error) &&
      preview.find("MaxLODSize")==std::string::npos &&
      preview.find("Fullscreen")==std::string::npos &&
      preview.find("DynamicShadows")!=std::string::npos &&
      !lod->isEnabled() && !texture_fullscreen->isEnabled() &&
      Read(path)==without_texture,
      "UE3 removed texture groups and fullscreen discard pending values")) return false;
  if(!Check(texture_page.Apply(&error) &&
      Read(path).contains("DynamicShadows=True") &&
      !Read(path).contains("TEXTUREGROUP_") &&
      Read(path+".ueoptimizer.ue3.bak")==without_texture,
      "UE3 texture removal does not block unrelated apply")) return false;
  if(!Check(texture_page.Restore(&error) && Read(path)==without_texture,
      "UE3 texture removal backup restores external edit")) return false;
  trace("texture restored");

  if(!Check(Write(path,original),"UE3 invalid texture fixture")) return false;
  QtUE3Page invalid_texture_page(scan);
  trace("invalid texture page constructed");
  auto* invalid_lod=invalid_texture_page.findChild<QSlider*>("ue3-slider-12");
  auto* invalid_shadows=invalid_texture_page.findChild<QtSwitch*>("ue3-toggle-0");
  if(!Check(invalid_lod && invalid_shadows,
      "UE3 invalid texture test controls exist")) return false;
  trace("invalid controls found");
  invalid_lod->setValue(25);
  trace("invalid lod staged");
  invalid_shadows->setChecked(true);
  trace("invalid shadows staged");
  QByteArray invalid_group=original;
  invalid_group.replace("MaxLODSize=4096","MaxLODSize=not-a-number");
  trace("invalid bytes prepared");
  if(!Check(Write(path,invalid_group) &&
      (trace("before invalid Preview"),true) &&
      invalid_texture_page.Preview(preview,&error) &&
      (trace("after invalid Preview"),true) &&
      preview.find("MaxLODSize")==std::string::npos &&
      preview.find("DynamicShadows")!=std::string::npos &&
      !invalid_lod->isEnabled() && Read(path)==invalid_group,
      "UE3 invalid MaxLODSize removes stale global texture cap")) return false;
  trace("invalid preview assertion passed");
  trace("before invalid Apply");
  if(!Check(invalid_texture_page.Apply(&error) &&
      Read(path).contains("MaxLODSize=not-a-number") &&
      Read(path).contains("DynamicShadows=True") &&
      Read(path+".ueoptimizer.ue3.bak")==invalid_group,
      "UE3 invalid texture group is preserved by unrelated apply")) return false;
  trace("complete");
  return true;
}
}

int main(int argc,char** argv) {
  QApplication app(argc,argv);
  std::string error;
  QFile catalog(":/ueopt/strings/es.json");
  if(!Check(catalog.open(QIODevice::ReadOnly),"embedded translation catalog"))return 1;
  const auto json=catalog.readAll();
  if(!Check(ueopt::Strings().LoadContent(
    std::string(json.constData(),size_t(json.size())),&error),
    "translation catalog")) return 1;
  const auto run=[](const char* name,bool (*test)()) {
    if(qEnvironmentVariableIsSet("UEOPT_QT_TEST_TRACE"))
      std::cerr<<"Qt UI smoke stage: "<<name<<"\n";
    return test();
  };
  if(!run("Modern",Modern) || !run("ModernPC",ModernPC) ||
     !run("UnifiedGraphics",UnifiedGraphics) ||
     !run("NonstandardValues",NonstandardValues) ||
     !run("LoggingAndPSOApply",LoggingAndPSOApply) ||
     !run("ShaderAsyncBundle",ShaderAsyncBundle) ||
     !run("GpuCrashDiagnosticsBundle",GpuCrashDiagnosticsBundle) ||
     !run("ParallelExperimentalBundle",ParallelExperimentalBundle) ||
     !run("UE3",UE3) || !run("UE3Parity",UE3Parity) ||
     !run("UE3RestoreSync",UE3RestoreSync) ||
     !run("UE3ExternalEdits",UE3ExternalEdits)) return 2;
  std::cout<<"Qt full UI smoke PASS (profiles, display, advanced, UE3 sliders/restore/external edits, backups)\n";
  return 0;
}
