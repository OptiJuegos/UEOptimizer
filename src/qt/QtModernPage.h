#pragma once
#include "QtSettingsPage.h"
#include "game/GameScanner.h"
#include "settings/DisplaySettings.h"
#include "settings/OptimizerSettings.h"
#include <array>
#include <filesystem>

class QComboBox;
class QLabel;
class QPushButton;
class QSpinBox;
class QSlider;
class QVBoxLayout;
class QtAdvancedPanel;
class QtGraphicsPanel;
class QtSwitch;
struct QtGraphicsSections;

class QtModernPage : public QtSettingsPage {
public:
  explicit QtModernPage(const ueopt::ScanResult& scan,QWidget* parent=nullptr);
  bool HasChanges() const override;
  bool Preview(std::string& result,std::string* error) override;
  bool Apply(std::string* error) override;
  bool Restore(std::string* error) override;
  bool SupportsPresets() const override {return true;}
  bool SavePreset(const std::filesystem::path& path,std::string* error) override;
  bool LoadPreset(const std::filesystem::path& path,std::string* error) override;
private:
  void BuildProfiles(QVBoxLayout* layout);
  void BuildBasicEffects(QVBoxLayout* layout,QtGraphicsSections& sections);
  void BuildDisplay(QVBoxLayout* layout);
  void BuildQuality(QVBoxLayout* layout);
  void UpdateControls();
  void UpdateDisplayChanged();
  void UpdateDisplayChoices();
  void UpdateQualityControls();
  void StagePreset(ueopt::OptimizationPreset preset);
  ueopt::AdvancedTweaks MergedTweaks() const;
  bool HasEngineChanges() const;

  std::filesystem::path engine_ini_;
  std::filesystem::path display_ini_;
  ueopt::UnrealGeneration generation_;
  ueopt::OptimizationSettings profile_;
  ueopt::AdvancedTweaks tweaks_;
  ueopt::DisplaySettings display_;
  ueopt::DisplaySettings detected_display_;
  bool engine_changed_=false;
  bool display_changed_=false;
  bool display_preset_staged_=false;
  bool advanced_changed_=false;
  bool force_dx11_=false;
  bool saved_force_dx11_=false;
  bool engine_valid_=true;
  bool display_valid_=true;
  std::string engine_error_;
  std::string display_error_;
  QtGraphicsPanel* graphics_=nullptr;
  QtAdvancedPanel* advanced_=nullptr;
  QSpinBox* width_=nullptr;
  QSpinBox* height_=nullptr;
  QSpinBox* fps_=nullptr;
  QSlider* output_resolution_=nullptr;
  QLabel* output_resolution_value_=nullptr;
  QSlider* internal_resolution_=nullptr;
  QLabel* internal_value_=nullptr;
  std::array<QPushButton*,3> mode_buttons_{{}};
  std::array<QPushButton*,6> fps_buttons_{{}};
  std::array<QPushButton*,2> rhi_buttons_{{}};
  std::array<std::array<QPushButton*,4>,7> quality_buttons_{{}};
  std::array<QLabel*,7> quality_status_{{}};
  std::array<QPushButton*,7> quality_reset_{{}};
  std::array<QPushButton*,3> quality_presets_{{}};
  std::array<QtSwitch*,5> graphics_controls_{{}};
};
