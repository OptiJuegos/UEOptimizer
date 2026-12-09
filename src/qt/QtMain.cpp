#include "QtMainWindow.h"
#include "engine/EngineDetectionRules.h"
#include "ui/TextCatalog.h"
#include <QApplication>
#include <QFont>
#include <QFontDatabase>
#include <QIcon>
#include <QMessageBox>
#include <QFile>

namespace {
bool EmbeddedUtf8(const QString& resource,std::string& bytes,std::string* error) {
  QFile file(resource);
  if(!file.open(QIODevice::ReadOnly)) {
    if(error)*error="No se pudo cargar el recurso integrado: "+resource.toStdString();
    return false;
  }
  const auto contents=file.readAll();
  bytes.assign(contents.constData(),size_t(contents.size()));
  return true;
}
}

int main(int argc,char** argv) {
  QApplication app(argc,argv);
  app.setWindowIcon(QIcon(":/ueopt/optiue.png"));
  std::string error;
  std::string translations,rules;
  if(!EmbeddedUtf8(":/ueopt/strings/es.json",translations,&error) ||
     !ueopt::Strings().LoadContent(translations,&error) ||
     !EmbeddedUtf8(":/ueopt/engine-detection.json",rules,&error) ||
     !ueopt::LoadEngineDetectionRulesContent(rules,&error)) {
    QMessageBox::critical(nullptr,"UEOptimizer",
      QString::fromUtf8(error.c_str()));
    return 2;
  }
  QFontDatabase::addApplicationFont(":/ueopt/Inter-Regular.ttf");
  QFontDatabase::addApplicationFont(":/ueopt/Inter-Bold.ttf");
  app.setFont(QFont("Inter",10));
  QFile theme(":/ueopt/qt-theme.qss");
  if(theme.open(QIODevice::ReadOnly))
    app.setStyleSheet(QString::fromUtf8(theme.readAll()));
  QtMainWindow window;
  window.show();
  return app.exec();
}
