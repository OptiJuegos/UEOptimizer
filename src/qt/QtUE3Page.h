#pragma once
#include "QtSettingsPage.h"
#include "game/GameScanner.h"
#include "settings/ue3/UE3Settings.h"
#include <array>
#include <vector>

class QLabel;
class QPushButton;
class QSlider;
class QSpinBox;
class QVBoxLayout;
class QtSwitch;

class QtUE3Page : public QtSettingsPage {
public:
  explicit QtUE3Page(const ueopt::ScanResult& scan,QWidget* parent=nullptr);
  bool HasChanges() const override;
  bool Preview(std::string& result,std::string* error) override;
  bool Apply(std::string* error) override;
  bool Restore(std::string* error) override;
private:
  void AddBoolean(QVBoxLayout* layout,size_t index);
  void AddSlider(QVBoxLayout* layout,int index);
  void StagePreset(ueopt::UE3VisualPreset preset);
  void UpdateControls();
  bool SyncFromDisk(std::string* error);
  std::filesystem::path ini_;
  ueopt::UE3Values detected_ = []{ueopt::UE3Values values{}; values.fill(-1);return values;}();
  ueopt::UE3Presence available_{};
  ueopt::UE3Options options_;
  ueopt::UE3TextureLODInfo lod_info_;
  int fullscreen_detected_=-1;
  int lod_detected_=-1;
  bool fullscreen_available_=false;
  bool lod_available_=false;
  bool loaded_=false;
  std::string error_;
  QSpinBox* width_=nullptr;
  QSpinBox* height_=nullptr;
  QPushButton* resolution_apply_=nullptr;
  QtSwitch* fullscreen_=nullptr;
  QLabel* fullscreen_status_=nullptr;
  QPushButton* fullscreen_reset_=nullptr;
  std::array<QtSwitch*,ueopt::kUE3Keys.size()> switches_{{}};
  std::array<QPushButton*,ueopt::kUE3Keys.size()> extra_reset_{{}};
  std::array<QSlider*,ueopt::kUE3Keys.size()> sliders_{{}};
  std::array<QLabel*,ueopt::kUE3Keys.size()> slider_status_{{}};
  std::array<QPushButton*,ueopt::kUE3Keys.size()> slider_reset_{{}};
};
