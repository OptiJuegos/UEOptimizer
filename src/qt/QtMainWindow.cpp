#include "QtMainWindow.h"
#include "QtSettingsPage.h"
#include "QtModernPage.h"
#include "QtUE3Page.h"
#include "engine/EngineDetector.h"
#include "settings/OptimizerSettings.h"
#include "ui/TextCatalog.h"
#include <QCoreApplication>
#include <QFileDialog>
#include <QFileIconProvider>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QFontMetrics>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollArea>
#include <QStackedWidget>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>
#include <algorithm>
#include <system_error>

namespace {
QString Utf8(const std::string& value) {return QString::fromUtf8(value.c_str());}
QString Path(const std::filesystem::path& value) {
  return QString::fromStdWString(value.wstring());
}
QFrame* Frame(const QString& name,QWidget* parent=nullptr) {
  auto* frame=new QFrame(parent);
  frame->setObjectName(name);
  return frame;
}
QLabel* Label(const QString& text,const char* id,QWidget* parent=nullptr) {
  auto* label=new QLabel(text,parent);
  label->setObjectName(id);
  label->setWordWrap(true);
  return label;
}
QScrollArea* Scroll(QWidget* content,QWidget* parent) {
  auto* scroll=new QScrollArea(parent);
  scroll->setWidgetResizable(true);
  scroll->setFrameShape(QFrame::NoFrame);
  scroll->setWidget(content);
  return scroll;
}
}

QtMainWindow::QtMainWindow(QWidget* parent):QWidget(parent) {
  setWindowTitle("UEOptimizer - OptiProjects");
  setWindowIcon(QIcon(":/ueopt/optiue.png"));
  setMinimumSize(780,500);
  resize(1120,780);
  wallpaper_.load(":/ueopt/background.png");

  auto* root=new QVBoxLayout(this);
  root->setSpacing(0);
  root->setContentsMargins(0,0,0,0);

  auto* header=Frame("header",this);
  header->setFixedHeight(68);
  auto* header_layout=new QHBoxLayout(header);
  header_layout->setContentsMargins(30,0,30,0);
  back_=new QPushButton(QString::fromUtf8("←"),header);
  back_->setObjectName("backButton");
  back_->setFixedSize(36,36);
  back_->hide();
  QObject::connect(back_,&QPushButton::clicked,this,[this]{ShowHome();});
  header_layout->addWidget(back_);
  auto* logo=new QLabel(header);
  logo->setPixmap(QPixmap(":/ueopt/opti-logo.png").scaled(
    176,27,Qt::KeepAspectRatio,Qt::SmoothTransformation));
  header_layout->addWidget(logo);
  header_layout->addStretch();
  root->addWidget(header);

  pages_=new QStackedWidget(this);
  auto* home=new QWidget();
  auto* home_layout=new QVBoxLayout(home);
  home_layout->setContentsMargins(32,28,32,42);
  home_layout->setSpacing(16);
  auto* hero=Frame("hero",home);
  auto* hero_layout=new QVBoxLayout(hero);
  hero_layout->setContentsMargins(35,28,35,28);
  hero_layout->setSpacing(10);
  hero_layout->addWidget(Label(QString::fromUtf8(
    "Bienvenido al optimizador de Unreal Engine"),"heroTitle",hero));
  hero_layout->addWidget(Label(Utf8(ueopt::Strings().Get(
    "rml.screen_overview.configura_el_rendimiento_de_tus_juegos_desde_una_sola_interfaz_en")),
    "lead",hero));
  home_layout->addWidget(hero);

  auto* library_card=Frame("card",home);
  auto* library_layout=new QVBoxLayout(library_card);
  library_layout->setContentsMargins(28,25,28,28);
  library_layout->setSpacing(13);
  library_layout->addWidget(Label(QString::fromUtf8("Biblioteca local"),"cardLabel",library_card));
  auto* line=new QHBoxLayout();
  auto* titles=new QVBoxLayout();
  titles->addWidget(Label(QString::fromUtf8("Mis juegos"),"sectionTitle",library_card));
  titles->addWidget(Label(Utf8(ueopt::Strings().Get(
    "rml.screen_games.juegos_que_ya_configuraste_o_agregaste_selecciona_cualquiera_para")),
    "subtle",library_card));
  games_count_=Label("0 juegos guardados","gamesCount",library_card);
  titles->addWidget(games_count_);
  line->addLayout(titles,1);
  auto* add=new QPushButton(QString::fromUtf8("Agregar juego"),library_card);
  add->setObjectName("primary");
  add->setMinimumSize(160,49);
  QObject::connect(add,&QPushButton::clicked,this,[this]{ChooseGame();});
  line->addWidget(add);
  library_layout->addLayout(line);
  games_layout_=new QVBoxLayout();
  games_layout_->setSpacing(8);
  library_layout->addLayout(games_layout_);
  home_layout->addWidget(library_card);
  home_layout->addStretch();
  pages_->addWidget(Scroll(home,pages_));

  settings_scroll_=Scroll(new QWidget(),pages_);
  pages_->addWidget(settings_scroll_);
  root->addWidget(pages_,1);

  dock_=Frame("dock",this);
  auto* dock_layout=new QVBoxLayout(dock_);
  dock_layout->setContentsMargins(24,12,24,12);
  dock_status_=Label(QString::fromUtf8("No hay cambios pendientes."),"hint",dock_);
  dock_layout->addWidget(dock_status_);
  auto* action_layout=new QHBoxLayout();
  apply_=new QPushButton(QString::fromUtf8("Aplicar"),dock_);
  apply_->setObjectName("primary");
  apply_->setEnabled(false);
  QObject::connect(apply_,&QPushButton::clicked,this,[this]{ApplyChanges();});
  action_layout->addWidget(apply_);
  save_preset_=new QPushButton(QString::fromUtf8("Guardar preset"),dock_);
  load_preset_=new QPushButton(QString::fromUtf8("Cargar preset"),dock_);
  QObject::connect(save_preset_,&QPushButton::clicked,this,
                   [this]{SaveCurrentPreset();});
  QObject::connect(load_preset_,&QPushButton::clicked,this,
                   [this]{LoadCurrentPreset();});
  action_layout->addWidget(save_preset_);
  action_layout->addWidget(load_preset_);
  auto* restore=new QPushButton(QString::fromUtf8("Restaurar respaldo"),dock_);
  QObject::connect(restore,&QPushButton::clicked,this,
                   [this]{RestoreChanges();});
  action_layout->addWidget(restore);
  action_layout->addStretch();
  dock_layout->addLayout(action_layout);
  dock_layout->addWidget(Label(Utf8(ueopt::Strings().Get(
    "rml.actions_dock_hint.guarda_engine_ini_y_gameusersettings_ini_cierra_el_juego_antes_de")),
    "dockHint",dock_));
  dock_->hide();
  root->addWidget(dock_);

  std::string error;
  if(!library_.Load(&error))
    QMessageBox::warning(this,"UEOptimizer",Utf8(error));
  RefreshLibrary();
  UpdateWallpaper();
  const auto arguments=QCoreApplication::arguments();
  if(arguments.size()>1 && QFileInfo(arguments[1]).isFile())
    OpenGame(std::filesystem::path(arguments[1].toStdWString()));
}

void QtMainWindow::RefreshLibrary() {
  while(auto* item=games_layout_->takeAt(0)) {
    delete item->widget();
    delete item;
  }
  const auto& games=library_.Games();
  games_count_->setText(QString::fromUtf8("%1 juegos guardados").arg(games.size()));
  if(games.empty()) {
    auto* empty=Label(QString::fromUtf8("Aún no has agregado juegos."),"empty",this);
    games_layout_->addWidget(empty);
    return;
  }
  for(const auto& game:games) {
    const auto executable=game.executable;
    const auto folder=game.manual_config_folder;
    const QString title=game.name.empty()?Path(executable.stem()):Utf8(game.name);
    auto* entry=new QPushButton(this);
    entry->setObjectName("gameEntry");
    entry->setAccessibleName(title);
    entry->setMinimumHeight(78);
    auto* entry_layout=new QHBoxLayout(entry);
    entry_layout->setContentsMargins(13,10,13,10);
    entry_layout->setSpacing(15);
    if(!game.icon_png.empty()) {
      auto* icon=new QLabel(entry);
      icon->setFixedSize(42,42);
      icon->setPixmap(QPixmap(Path(game.icon_png)).scaled(
        42,42,Qt::KeepAspectRatio,Qt::SmoothTransformation));
      icon->setAttribute(Qt::WA_TransparentForMouseEvents);
      entry_layout->addWidget(icon);
    }
    auto* details=new QVBoxLayout();
    details->setSpacing(4);
    auto* name=Label(title,"gameTitle",entry);
    auto* path=Label(Path(executable),"gamePath",entry);
    name->setAttribute(Qt::WA_TransparentForMouseEvents);
    path->setAttribute(Qt::WA_TransparentForMouseEvents);
    details->addWidget(name);
    details->addWidget(path);
    entry_layout->addLayout(details,1);
    auto* action=Label(QString::fromUtf8("Abrir ajustes"),"gameAction",entry);
    action->setAttribute(Qt::WA_TransparentForMouseEvents);
    entry_layout->addWidget(action);
    QObject::connect(entry,&QPushButton::clicked,this,[this,executable,folder]{
      OpenGame(executable,folder);
    });
    games_layout_->addWidget(entry);
  }
}

void QtMainWindow::ChooseGame() {
  const QString executable=QFileDialog::getOpenFileName(this,
    QString::fromUtf8("Seleccionar ejecutable"),QString(),
    QString::fromLatin1("Ejecutables (*.exe)"));
  if(!executable.isEmpty())
    OpenGame(std::filesystem::path(executable.toStdWString()),{},true);
}

void QtMainWindow::OpenGame(const std::filesystem::path& executable,
    const std::filesystem::path& manual_config_folder,bool add_to_library) {
  if(settings_ && settings_->HasChanges() && QMessageBox::question(
      this,"UEOptimizer",QString::fromUtf8(
        "Abrir otro juego o volver a analizar descartará los cambios pendientes. ¿Continuar?"))!=
      QMessageBox::Yes) return;
  const auto request=++scan_request_;
  const auto loading=QString::fromUtf8("Analizando el juego y buscando sus ajustes...");
  if(pages_->currentIndex()==0)games_count_->setText(loading);
  else dock_status_->setText(loading);
  auto* watcher=new QFutureWatcher<ueopt::ScanResult>(this);
  QObject::connect(watcher,&QFutureWatcher<ueopt::ScanResult>::finished,
    this,[this,watcher,request,executable,manual_config_folder,add_to_library]{
      const auto result=watcher->result();
      watcher->deleteLater();
      if(request!=scan_request_)return;
      games_count_->setText(QString::fromUtf8("%1 juegos guardados")
        .arg(library_.Games().size()));
      if(!ueopt::CanOpenUnrealSettings(result.engine)) {
        if(settings_)dock_status_->setText(settings_->HasChanges()?
          QString::fromUtf8("Hay cambios pendientes de aplicar."):
          QString::fromUtf8("No hay cambios pendientes."));
        QMessageBox::information(this,"UEOptimizer",QString::fromUtf8(
          "No se pudo confirmar que este ejecutable use Unreal Engine. "
          "No se habilitarán ajustes para un motor desconocido."));
        return;
      }
      if(add_to_library) {
        std::string error;
        if(!library_.AddOrUpdate(executable,false,&error,manual_config_folder)) {
          if(settings_)dock_status_->setText(settings_->HasChanges()?
            QString::fromUtf8("Hay cambios pendientes de aplicar."):
            QString::fromUtf8("No hay cambios pendientes."));
          QMessageBox::warning(this,"UEOptimizer",Utf8(error));
          return;
        }
        RefreshLibrary();
      }
      selected_=executable;
      manual_config_folder_=manual_config_folder;
      scan_=result;
      dock_status_->setText(QString::fromUtf8("No hay cambios pendientes."));
      ShowSettings(scan_);
    });
  watcher->setFuture(QtConcurrent::run([executable,manual_config_folder]{
    return ueopt::Scan(executable,manual_config_folder);
  }));
}

void QtMainWindow::ShowSettings(const ueopt::ScanResult& scan) {
  ++scan_request_;
  auto* content=new QWidget();
  auto* layout=new QVBoxLayout(content);
  layout->setContentsMargins(32,28,32,42);
  layout->setSpacing(16);
  auto* selected_card=Frame("card",content);
  selected_card->setProperty("settingsSection","selectedGame");
  auto* selected_layout=new QHBoxLayout(selected_card);
  selected_layout->setContentsMargins(24,18,24,18);
  selected_layout->setSpacing(16);
  const auto selected_path=QFileInfo(Path(selected_)).absoluteFilePath();
  const auto& games=library_.Games();
  const auto saved=std::find_if(games.begin(),games.end(),
    [&selected_path](const ueopt::SavedGame& game) {
      return QFileInfo(Path(game.executable)).absoluteFilePath().compare(
        selected_path,Qt::CaseInsensitive)==0;
    });
  auto* game_icon=new QLabel(selected_card);
  game_icon->setFixedSize(48,48);
  QPixmap icon;
  if(saved!=games.end() && !saved->icon_png.empty())
    icon.load(Path(saved->icon_png));
  if(icon.isNull())
    icon=QFileIconProvider().icon(QFileInfo(Path(selected_))).pixmap(48,48);
  game_icon->setPixmap(icon.scaled(48,48,Qt::KeepAspectRatio,Qt::SmoothTransformation));
  selected_layout->addWidget(game_icon);
  auto* game_details=new QVBoxLayout();
  game_details->setSpacing(4);
  game_details->addWidget(Label(QString::fromUtf8("Estás optimizando este juego"),
    "subtle",selected_card));
  game_details->addWidget(Label(saved!=games.end() && !saved->name.empty()?
    Utf8(saved->name):Path(selected_.stem()),"gameTitle",selected_card));
  game_details->addWidget(Label(Path(selected_),"gamePath",selected_card));
  selected_layout->addLayout(game_details,1);
  layout->addWidget(selected_card);
  auto* hero=Frame("hero",content);
  auto* hero_layout=new QVBoxLayout(hero);
  hero_layout->setContentsMargins(35,28,35,28);
  auto* hero_title=Label(QString::fromUtf8("Optimización gráfica"),"heroTitle",hero);
  hero_title->setAlignment(Qt::AlignCenter);
  hero_layout->addWidget(hero_title);
  auto* engine_label=Label(QString::fromUtf8("Motor: %1").arg(
    QString::fromLatin1(ueopt::UnrealGenerationName(scan.engine.generation))),
    "heroEngine",hero);
  engine_label->setAlignment(Qt::AlignCenter);
  hero_layout->addWidget(engine_label);
  auto* selection_actions=new QHBoxLayout();
  selection_actions->addStretch();
  auto* ini_button=new QPushButton(QString::fromUtf8("Elegir carpeta INI"),hero);
  auto* rescan_button=new QPushButton(QString::fromUtf8("Volver a analizar"),hero);
  QObject::connect(ini_button,&QPushButton::clicked,this,
                   [this]{ChooseIniFolder();});
  QObject::connect(rescan_button,&QPushButton::clicked,this,[this]{
    if(selected_.empty()) return;
    OpenGame(selected_,manual_config_folder_);
  });
  selection_actions->addWidget(ini_button);
  selection_actions->addWidget(rescan_button);
  selection_actions->addStretch();
  hero_layout->addLayout(selection_actions);
  layout->addWidget(hero);
  auto* preview_card=Frame("card",content);
  auto* preview_layout=new QVBoxLayout(preview_card);
  preview_layout->setContentsMargins(22,19,22,19);
  auto* preview_header=new QHBoxLayout();
  auto* preview_titles=new QVBoxLayout();
  preview_titles->addWidget(Label(QString::fromUtf8("Control de cambios"),
                                 "cardLabel",preview_card));
  preview_titles->addWidget(Label(QString::fromUtf8("Vista previa de archivos INI"),
                                 "previewTitle",preview_card));
  preview_header->addLayout(preview_titles,1);
  auto* preview_button=new QPushButton(QString::fromUtf8("Ver cambios"),preview_card);
  QObject::connect(preview_button,&QPushButton::clicked,this,
                   [this]{PreviewChanges();});
  preview_header->addWidget(preview_button);
  preview_layout->addLayout(preview_header);
  preview_=new QTextEdit(preview_card);
  preview_->setObjectName("previewChanges");
  preview_->setReadOnly(true);
  preview_->setFixedHeight(78);
  preview_->setPlainText(Utf8(ueopt::Strings().Get(
    "rml.preview_changes.pulsa_ver_cambios_para_comparar_los_ajustes_seleccionados_con_amb")));
  preview_layout->addWidget(preview_);
  preview_layout->addWidget(Label(Utf8(ueopt::Strings().Get(
    "rml.preview_panel.la_vista_previa_muestra_los_valores_previstos_solo_pulsar_aplicar")),
    "warningHint",preview_card));
  settings_=scan.engine.generation==ueopt::UnrealGeneration::UE3?
    static_cast<QtSettingsPage*>(new QtUE3Page(scan,content)):
    static_cast<QtSettingsPage*>(new QtModernPage(scan,content));
  settings_->SetChangedCallback([this](bool changed){
    apply_->setEnabled(changed);
    dock_status_->setText(changed?QString::fromUtf8("Hay cambios pendientes de aplicar."):
      QString::fromUtf8("No hay cambios pendientes."));
  });
  layout->addWidget(settings_);
  const bool presets=settings_->SupportsPresets();
  save_preset_->setVisible(presets);
  load_preset_->setVisible(presets);

  auto* files_card=Frame("card",content);
  auto* files_layout=new QVBoxLayout(files_card);
  files_layout->setContentsMargins(24,18,24,24);
  files_layout->addWidget(Label(QString::fromUtf8("Archivos encontrados"),
                                "cardLabel",files_card));
  if(scan.configs.empty())
    files_layout->addWidget(Label(QString::fromUtf8(
      "No se encontraron archivos INI reconocidos."),"hint",files_card));
  else
    for(size_t i=0;i<scan.configs.size() && i<60;++i) {
      const auto& file=scan.configs[i];
      auto* item=Frame("fileCard",files_card);
      auto* item_layout=new QVBoxLayout(item);
      item_layout->setContentsMargins(14,12,14,12);
      item_layout->setSpacing(7);
      auto* heading=new QHBoxLayout();
      heading->addWidget(Label(Utf8(file.category),"fileType",item),1);
      heading->addWidget(Label(Utf8(file.source),"fileSource",item));
      item_layout->addLayout(heading);
      item_layout->addWidget(Label(Path(file.path),"filePath",item));
      files_layout->addWidget(item);
    }
  layout->addWidget(files_card);
  layout->addWidget(preview_card);
  layout->addStretch();
  settings_scroll_->setWidget(content);
  pages_->setCurrentIndex(1);
  dock_->show();
  back_->show();
}

void QtMainWindow::ShowHome() {
  if(settings_ && settings_->HasChanges() &&
     QMessageBox::question(this,"UEOptimizer",QString::fromUtf8(
       "Hay cambios pendientes. ¿Volver a Mis juegos sin aplicarlos?"))!=
       QMessageBox::Yes) return;
  ++scan_request_;
  games_count_->setText(QString::fromUtf8("%1 juegos guardados")
    .arg(library_.Games().size()));
  settings_scroll_->setWidget(new QWidget());
  settings_=nullptr;
  preview_=nullptr;
  pages_->setCurrentIndex(0);
  dock_->hide();
  back_->hide();
}

void QtMainWindow::ApplyChanges() {
  if(!settings_ || !settings_->HasChanges()) return;
  std::string plan,error;
  if(!settings_->Preview(plan,&error)) {
    QMessageBox::warning(this,"UEOptimizer",Utf8(error));
    return;
  }
  QMessageBox question(QMessageBox::Question,"UEOptimizer",
    QString::fromUtf8("¿Aplicar los cambios seleccionados? Se crearán los respaldos originales."),
    QMessageBox::Yes|QMessageBox::No,this);
  question.setInformativeText(Utf8(plan.substr(0,1200)));
  question.setDetailedText(Utf8(plan));
  question.setButtonText(QMessageBox::Yes,QString::fromUtf8("Aplicar"));
  question.setButtonText(QMessageBox::No,QString::fromUtf8("Cancelar"));
  question.setDefaultButton(QMessageBox::No);
  question.setEscapeButton(QMessageBox::No);
  if(question.exec()!=QMessageBox::Yes) return;
  if(!settings_->Apply(&error))
    QMessageBox::warning(this,"UEOptimizer",Utf8(error));
  else {
    std::string library_error;
    library_.AddOrUpdate(selected_,true,&library_error,manual_config_folder_);
    RefreshLibrary();
    scan_=ueopt::Scan(selected_,manual_config_folder_);
    ShowSettings(scan_);
    dock_status_->setText(QString::fromUtf8("Cambios guardados correctamente."));
  }
}

void QtMainWindow::PreviewChanges() {
  if(!settings_ || !preview_) return;
  std::string result,error;
  if(!settings_->Preview(result,&error)) result=error;
  preview_->setPlainText(Utf8(result));
}

void QtMainWindow::RestoreChanges() {
  if(!settings_ || QMessageBox::question(this,"UEOptimizer",
      QString::fromUtf8("¿Restaurar los archivos desde los respaldos de UEOptimizer?"))!=
      QMessageBox::Yes) return;
  std::string error;
  if(!settings_->Restore(&error))
    QMessageBox::warning(this,"UEOptimizer",Utf8(error));
  else {
    scan_=ueopt::Scan(selected_,manual_config_folder_);
    ShowSettings(scan_);
    if(!error.empty()) QMessageBox::information(this,"UEOptimizer",Utf8(error));
    dock_status_->setText(QString::fromUtf8("Respaldo restaurado."));
  }
}

void QtMainWindow::SaveCurrentPreset() {
  if(!settings_ || !settings_->SupportsPresets()) return;
  const QString file=QFileDialog::getSaveFileName(this,
    QString::fromUtf8("Guardar preset"),QString(),"UEOptimizer (*.ueopt)");
  if(file.isEmpty()) return;
  std::string error;
  if(!settings_->SavePreset(std::filesystem::path(file.toStdWString()),&error))
    QMessageBox::warning(this,"UEOptimizer",Utf8(error));
}

void QtMainWindow::LoadCurrentPreset() {
  if(!settings_ || !settings_->SupportsPresets()) return;
  const QString file=QFileDialog::getOpenFileName(this,
    QString::fromUtf8("Cargar preset"),QString(),"UEOptimizer (*.ueopt)");
  if(file.isEmpty()) return;
  std::string error;
  if(!settings_->LoadPreset(std::filesystem::path(file.toStdWString()),&error))
    QMessageBox::warning(this,"UEOptimizer",Utf8(error));
}

void QtMainWindow::ChooseIniFolder() {
  if(selected_.empty()) return;
  const QString folder=QFileDialog::getExistingDirectory(
    this,QString::fromUtf8("Seleccionar carpeta de configuración"));
  if(folder.isEmpty()) return;
  const auto manual=std::filesystem::path(folder.toStdWString());
  const auto rescanned=ueopt::Scan(selected_,manual);
  const bool matched=std::any_of(rescanned.configs.begin(),rescanned.configs.end(),
      [](const ueopt::Config& config){return config.source=="Seleccion manual";});
  if(!matched) {
    QMessageBox::information(this,"UEOptimizer",QString::fromUtf8(
      "La carpeta no contiene configuraciones compatibles del juego."));
    return;
  }
  if(settings_ && settings_->HasChanges() && QMessageBox::question(
      this,"UEOptimizer",QString::fromUtf8(
        "Cambiar de carpeta descartará los ajustes pendientes. ¿Continuar?"))!=
      QMessageBox::Yes) return;
  manual_config_folder_=manual;
  std::string error;
  library_.AddOrUpdate(selected_,false,&error,manual_config_folder_);
  RefreshLibrary();
  scan_=rescanned;
  ShowSettings(scan_);
}

void QtMainWindow::UpdateWallpaper() {
  if(wallpaper_.isNull()) return;
  scaled_wallpaper_=wallpaper_.scaled(size(),Qt::KeepAspectRatioByExpanding,
                                     Qt::FastTransformation);
}

void QtMainWindow::resizeEvent(QResizeEvent* event) {
  QWidget::resizeEvent(event);
  UpdateWallpaper();
}

void QtMainWindow::paintEvent(QPaintEvent* event) {
  QWidget::paintEvent(event);
  QPainter painter(this);
  painter.fillRect(rect(),QColor("#303734"));
  if(!scaled_wallpaper_.isNull())
    painter.drawPixmap((width()-scaled_wallpaper_.width())/2,
                       (height()-scaled_wallpaper_.height())/2,scaled_wallpaper_);
}
