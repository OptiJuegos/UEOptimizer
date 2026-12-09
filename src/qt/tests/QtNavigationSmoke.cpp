#include "../QtMainWindow.h"
#include "engine/EngineDetectionRules.h"
#include "ui/TextCatalog.h"
#include <QApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QFontDatabase>
#include <QIcon>
#include <QLabel>
#include <QPixmap>
#include <QPushButton>
#include <QStackedWidget>
#include <QTemporaryDir>
#include <QThread>
#include <array>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <vector>

namespace {
bool Check(bool condition,const char* message) {
  if(!condition) std::cerr<<"Qt navigation smoke FAIL: "<<message<<"\n";
  return condition;
}
bool Write(const QString& path,const QByteArray& data) {
  QDir().mkpath(QFileInfo(path).absolutePath());
  QFile file(path);
  return file.open(QIODevice::WriteOnly) && file.write(data)==data.size();
}
QByteArray Read(const QString& path) {
  QFile file(path);
  if(!file.open(QIODevice::ReadOnly))return {};
  return file.readAll();
}
void MakeExe(const QString& path) {
  // A synthetic PE with an Unreal build marker, never a real game executable.
  std::vector<unsigned char> bytes(0x1400,0);
  bytes[0]='M';bytes[1]='Z';bytes[0x3c]=0x80;
  bytes[0x80]='P';bytes[0x81]='E';bytes[0x84]=0x64;bytes[0x85]=0x86;
  bytes[0x86]=1;bytes[0x94]=0xf0;bytes[0x98]=0x0b;bytes[0x99]=0x02;
  for(size_t i=0;i<6;++i)bytes[0x188+i]=".rdata"[i];
  bytes[0x188+9]=0x10;bytes[0x188+13]=0x10;
  bytes[0x188+17]=0x10;bytes[0x188+21]=0x04;
  size_t pos=0x400;
  for(char c:std::string("++UE4+Release-4.27")) {
    bytes[pos++]=static_cast<unsigned char>(c);
    bytes[pos++]=0;
  }
  Write(path,QByteArray(reinterpret_cast<const char*>(bytes.data()),int(bytes.size())));
}
}

int main(int argc,char** argv) {
  QApplication app(argc,argv);
  QTemporaryDir temporary;
  if(!Check(temporary.isValid(),"temporary directory"))return 1;
  QFile embedded_rules(":/ueopt/engine-detection.json");
  QFile embedded_strings(":/ueopt/strings/es.json");
  QFile embedded_theme(":/ueopt/qt-theme.qss");
  QFile embedded_license(":/ueopt/INTER-LICENSE.txt");
  const QPixmap wallpaper(":/ueopt/background.png");
  const QPixmap logo(":/ueopt/opti-logo.png");
  const QIcon icon(":/ueopt/optiue.png");
  if(!Check(embedded_rules.open(QIODevice::ReadOnly) &&
      embedded_strings.open(QIODevice::ReadOnly) &&
      embedded_theme.open(QIODevice::ReadOnly) &&
      embedded_license.open(QIODevice::ReadOnly) &&
      !wallpaper.isNull() && !logo.isNull() && !icon.isNull() &&
      QFontDatabase::addApplicationFont(":/ueopt/Inter-Regular.ttf")>=0 &&
      QFontDatabase::addApplicationFont(":/ueopt/Inter-Bold.ttf")>=0,
      "all Qt assets are embedded in the executable"))return 1;
  std::string error;
  const auto rules=embedded_rules.readAll();
  const auto strings=embedded_strings.readAll();
  if(!Check(ueopt::LoadEngineDetectionRulesContent(
      std::string(rules.constData(),size_t(rules.size())),&error) &&
      ueopt::Strings().LoadContent(
      std::string(strings.constData(),size_t(strings.size())),&error),
      "rules and translations"))return 1;
  const auto exe=temporary.path()+"/ExampleGame/Binaries/Win64/ExampleGame.exe";
  const auto ini=temporary.path()+"/ExampleGame/Saved/Config/WindowsNoEditor/Engine.ini";
  const QByteArray ini_original("[SystemSettings]\r\nr.ShadowQuality=3\r\n");
  MakeExe(exe);
  if(!Check(Write(ini,ini_original),"read-only game fixture"))return 1;
  const auto local=temporary.path()+"/AppData";
  const auto library=local+"/UEOptimizer/games.txt";
  if(!Check(Write(library,exe.toUtf8()+"\tExampleGame\t0\t\n"),
      "isolated library fixture"))return 1;
  const wchar_t* previous=_wgetenv(L"LOCALAPPDATA");
  const std::wstring old=previous?previous:L"";
  _wputenv_s(L"LOCALAPPDATA",local.toStdWString().c_str());
  QtMainWindow window;
  window.show();
  app.processEvents();
  auto* entry=window.findChild<QPushButton*>("gameEntry");
  auto* back=window.findChild<QPushButton*>("backButton");
  auto* count=window.findChild<QLabel*>("gamesCount");
  auto* pages=window.findChild<QStackedWidget*>();
  bool passed=Check(entry && back && count && pages &&
    pages->currentIndex()==0,"game entry and home page");
  if(passed) {
    entry->click();
    passed=Check(count->text().contains(QString::fromUtf8("Analizando")) &&
      pages->currentIndex()==0,"scan starts without blocking the home page");
    QElapsedTimer timer;timer.start();
    while(timer.elapsed()<10000 && !window.findChild<QLabel*>("heroEngine")) {
      app.processEvents();
      QThread::msleep(5);
    }
    auto* engine=window.findChild<QLabel*>("heroEngine");
    passed=Check(passed && engine && engine->text().contains("Unreal Engine 4") &&
      pages->currentIndex()==1 && Read(ini)==ini_original &&
      !QFile::exists(ini+".ueoptimizer.bak"),
      "async settings load, engine detection and unchanged INI");
    if(passed) {
      QPushButton* rescan=nullptr;
      for(auto* button:window.findChildren<QPushButton*>())
        if(button->text()==QString::fromUtf8("Volver a analizar")) {
          rescan=button;
          break;
        }
      passed=Check(rescan && back->isVisible(),"rescan and Back available");
      if(passed) {
        rescan->click();
        back->click();
        for(int i=0;i<60;++i) {app.processEvents();QThread::msleep(5);}
        passed=Check(pages->currentIndex()==0 &&
          !window.findChild<QLabel*>("heroEngine") &&
          count->text().contains("1 juegos guardados") &&
          Read(ini)==ini_original,
          "stale rescan cannot reopen settings after returning home");
      }
    }
  }
  window.hide();
  _wputenv_s(L"LOCALAPPDATA",old.c_str());
  if(passed)std::cout<<"Qt navigation smoke PASS (async scan, cancel, INI unchanged)\n";
  return passed?0:1;
}
