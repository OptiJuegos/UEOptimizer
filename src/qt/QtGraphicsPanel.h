#pragma once
#include "engine/EngineDetector.h"
#include "settings/OptimizerSettings.h"
#include <QWidget>
#include <filesystem>
#include <functional>
#include <string>

class QVBoxLayout;
struct QtGraphicsSections {
  QVBoxLayout* shadows=nullptr;
  QVBoxLayout* antialiasing=nullptr;
  QVBoxLayout* fog=nullptr;
  QVBoxLayout* effects=nullptr;
  QVBoxLayout* detail=nullptr;
  QVBoxLayout* experimental=nullptr;
};

class QtGraphicsPanel : public QWidget {
public:
  QtGraphicsPanel(const std::filesystem::path& engine_ini,
                  ueopt::UnrealGeneration generation,QWidget* parent=nullptr,
                  const QtGraphicsSections* sections=nullptr);
  void SetChangedCallback(std::function<void(bool)> callback);
  bool HasChanges() const;
  bool Apply(std::string* error);
  const ueopt::AdvancedTweaks& PendingTweaks() const {return tweaks_;}
  void ClearPending();
  void AddMemoryOptions(QVBoxLayout* layout);
private:
  void AddEffect(QVBoxLayout* layout,size_t index);
  void RefreshEffectLevel(size_t index);
  void AddFilmGrain(QVBoxLayout* layout);
  void AddFxaa(QVBoxLayout* layout);
  void AddQuality(QVBoxLayout* layout,size_t index);
  void RefreshQualityChoice(size_t index);
  void Changed();

  std::filesystem::path ini_;
  ueopt::UnrealGeneration generation_;
  ueopt::AdvancedTweaks tweaks_;
  QWidget* controls_root_=this;
  std::function<void(bool)> changed_;
  bool loaded_=true;
  std::string load_error_;
};
