#pragma once
#include "game/GameLibrary.h"
#include "game/GameScanner.h"
#include <QPixmap>
#include <QWidget>
#include <cstdint>

class QFrame;
class QLabel;
class QPushButton;
class QScrollArea;
class QStackedWidget;
class QVBoxLayout;
class QTextEdit;
class QtSettingsPage;

class QtMainWindow : public QWidget {
public:
  explicit QtMainWindow(QWidget* parent=nullptr);
protected:
  void paintEvent(QPaintEvent* event) override;
  void resizeEvent(QResizeEvent* event) override;
private:
  void RefreshLibrary();
  void ChooseGame();
  void OpenGame(const std::filesystem::path& executable,
                const std::filesystem::path& manual_config_folder={},
                bool add_to_library=false);
  void ShowSettings(const ueopt::ScanResult& scan);
  void ShowHome();
  void ApplyChanges();
  void PreviewChanges();
  void RestoreChanges();
  void SaveCurrentPreset();
  void LoadCurrentPreset();
  void ChooseIniFolder();
  void UpdateWallpaper();

  ueopt::GameLibrary library_;
  QPixmap wallpaper_;
  QPixmap scaled_wallpaper_;
  QStackedWidget* pages_=nullptr;
  QScrollArea* settings_scroll_=nullptr;
  QVBoxLayout* games_layout_=nullptr;
  QLabel* games_count_=nullptr;
  QLabel* dock_status_=nullptr;
  QPushButton* back_=nullptr;
  QPushButton* apply_=nullptr;
  QPushButton* save_preset_=nullptr;
  QPushButton* load_preset_=nullptr;
  QFrame* dock_=nullptr;
  QTextEdit* preview_=nullptr;
  QtSettingsPage* settings_=nullptr;
  ueopt::ScanResult scan_;
  std::filesystem::path selected_;
  std::filesystem::path manual_config_folder_;
  std::uint64_t scan_request_=0;
};
