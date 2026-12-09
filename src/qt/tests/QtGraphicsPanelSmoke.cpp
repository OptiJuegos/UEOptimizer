#include "../QtGraphicsPanel.h"
#include "../QtSwitch.h"
#include "ui/TextCatalog.h"
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QTemporaryDir>
#include <iostream>

namespace {
bool Check(bool condition,const char* message) {
  if(!condition) std::cerr<<"Qt graphics smoke FAIL: "<<message<<"\n";
  return condition;
}
}

int main(int argc,char** argv) {
  QApplication app(argc,argv);
  QTemporaryDir temp;
  if(!Check(temp.isValid(),"temporary folder")) return 1;
  const QString config_dir=temp.path()+"/Saved/Config/WindowsNoEditor";
  if(!Check(QDir().mkpath(config_dir),"INI directory")) return 2;
  const QString ini_file=config_dir+"/Engine.ini";
  QFile source(ini_file);
  if(!Check(source.open(QIODevice::WriteOnly),"INI fixture")) return 3;
  const QByteArray original("[SystemSettings]\r\n"
                            "r.DisableDistortion=0\r\n"
                            "r.Shadow.DistanceScale=1.37\r\n"
                            "r.AOGlobalDFResolution=777\r\n"
                            "SomeUnrelatedKey=Stay\r\n");
  source.write(original);
  source.close();
  QFile catalog(":/ueopt/strings/es.json");
  if(!Check(catalog.open(QIODevice::ReadOnly),"embedded translation catalog"))return 3;
  const auto strings=catalog.readAll();
  if(!Check(ueopt::Strings().LoadContent(
      std::string(strings.constData(),size_t(strings.size()))),
      "embedded translations loaded"))return 3;

  QtGraphicsPanel panel(std::filesystem::path(ini_file.toStdWString()),
                        ueopt::UnrealGeneration::UE5);
  auto* refraction=panel.findChild<QtSwitch*>("refraction");
  auto* distortion=panel.findChild<QtSwitch*>("distortion");
  auto* grain=panel.findChild<QtSwitch*>("film-grain");
  auto* fxaa=panel.findChild<QSlider*>("fxaaSlider");
  auto* shadow_status=panel.findChild<QLabel*>(
    "graphic-quality-status-shadow-distance");
  auto* field_status=panel.findChild<QLabel*>(
    "graphic-quality-status-global-df-resolution");
  auto* shadow_slider=panel.findChild<QSlider*>(
    "graphic-quality-slider-shadow-distance");
  auto* field_slider=panel.findChild<QSlider*>(
    "graphic-quality-slider-global-df-resolution");
  auto* shadow_reset=panel.findChild<QPushButton*>(
    "graphic-quality-reset-shadow-distance");
  auto* field_reset=panel.findChild<QPushButton*>(
    "graphic-quality-reset-global-df-resolution");
  if(!Check(refraction && distortion && grain && fxaa,"Qt widgets exist")) return 4;
  if(!Check(refraction->isChecked() && distortion->isChecked() &&
            grain->isChecked() && fxaa->value()==1 && !panel.HasChanges() &&
            shadow_status && field_status && shadow_slider && field_slider &&
            shadow_reset && field_reset &&
            shadow_status->text().contains("1.37") &&
            field_status->text().contains("777") &&
            shadow_reset->isHidden() && field_reset->isHidden() &&
            shadow_slider->height()>=30 && field_slider->height()>=30 &&
            !panel.findChild<QtSwitch*>("particle-lights"),
            "detected and default settings")) return 5;

  if(!Check(source.open(QIODevice::ReadOnly) && source.readAll()==original,
            "viewing nonstandard graphics never writes INI")) return 11;
  source.close();
  refraction->setChecked(false);
  distortion->setChecked(false);
  grain->setChecked(false);
  fxaa->setValue(4);
  shadow_slider->setValue(3);
  field_slider->setValue(2);
  if(!Check(!shadow_reset->isHidden() && !field_reset->isHidden() &&
      shadow_status->text().contains("1.00") &&
      field_status->text().contains("256"),
      "sliders stage selected shadow and field resolution")) return 13;
  shadow_reset->click();
  field_reset->click();
  if(!Check(shadow_reset->isHidden() && field_reset->isHidden() &&
      shadow_status->text().contains("1.37") &&
      field_status->text().contains("777"),
      "sliders revert nonstandard values")) return 14;
  shadow_slider->setValue(3);
  field_slider->setValue(2);
  if(!Check(panel.HasChanges(),"pending graphics changes")) return 6;
  std::string error;
  if(!Check(panel.Apply(&error),"INI save and backup")) {
    std::cerr<<error<<"\n";
    return 7;
  }
  if(!Check(!panel.HasChanges(),"pending state cleared")) return 8;
  if(!Check(shadow_slider->value()==3 && field_slider->value()==2 &&
      shadow_reset->isHidden() && field_reset->isHidden() &&
      shadow_status->text().contains("Detectado: 1.00") &&
      field_status->text().contains("Detectado: 256"),
      "quality sliders refresh after apply")) return 12;
  if(!Check(source.open(QIODevice::ReadOnly),"saved INI")) return 9;
  const QByteArray updated=source.readAll();
  source.close();
  if(!Check(updated.contains("r.RefractionQuality=0") &&
            updated.contains("r.DisableDistortion=1") &&
            updated.contains("r.FilmGrain=0") &&
            updated.contains("r.FXAA.Quality=4") &&
            updated.contains("r.Shadow.DistanceScale=1.00") &&
            updated.contains("r.AOGlobalDFResolution=256") &&
            updated.contains("SomeUnrelatedKey=Stay"),"preserved unrelated INI")) return 10;
  std::cout<<"Qt graphics smoke PASS (switches, FXAA, INI, backup)\n";
  return 0;
}
