#pragma once
#include "settings/OptimizerSettings.h"
#include "engine/EngineDetector.h"
#include <QWidget>
#include <functional>
#include <vector>

class QVBoxLayout;
class QComboBox;
struct QtGraphicsSections;
class QtAdvancedPanel : public QWidget {
public:
  QtAdvancedPanel(ueopt::AdvancedTweaks& tweaks,ueopt::UnrealGeneration generation,
                  std::function<void()> changed,QWidget* parent=nullptr,
                  const QtGraphicsSections* sections=nullptr);
  bool HasChanges() const;
  void SyncAfterApply();
  QVBoxLayout* MemoryLayout() const {return memory_layout_;}
private:
  void AddToggle(QVBoxLayout* layout,const QString& name,const QString& hint,
                 bool current,std::function<void(bool)> setter);
  QComboBox* AddChoice(QVBoxLayout* layout,const QString& name,const QString& hint,
                 int current,const std::vector<int>& values,
                 std::function<void(int)> setter,const QString& suffix=QString());
  void AddChoiceButtons(QVBoxLayout* layout,const QString& name,const QString& hint,
                 int detected,const std::vector<int>& values,
                 std::function<void(int)> setter,std::function<void()> keep,
                 const QString& suffix=QString(),int suggested=-1,
                 const std::vector<QString>& labels={});
  void AddChoiceSlider(QVBoxLayout* layout,const QString& name,const QString& key,
                 std::function<int()> detected,const std::vector<int>& values,
                 std::function<void(int)> setter,std::function<void()> keep,
                 const QString& suffix=QString(),int suggested=-1,int fallback=-1);
  void AddRange(QVBoxLayout* layout,const QString& name,const QString& hint,
                int current,int minimum,int maximum,int step,
                std::function<void(int)> setter);
  void AddRangeKeep(QVBoxLayout* layout,const QString& name,const QString& key,
                    std::function<double()> detected,int minimum,int maximum,int step,
                    std::function<void(int)> setter,std::function<void()> keep,
                    const QString& suffix,const QString& hint);
  void AddLoggingChoices(QVBoxLayout* layout);
  void CancelShaderAsyncBundle();
  void RefreshShaderAsyncBundle();
  void RefreshGpuCrashDiagnostics();
  void RefreshParallelExperimental();
  ueopt::AdvancedTweaks& tweaks_;
  ueopt::AdvancedTweaks original_;
  ueopt::AdvancedTweaks shader_async_before_;
  bool shader_async_enabled_=false;
  ueopt::UnrealGeneration generation_;
  std::function<void()> changed_;
  QWidget* controls_root_=this;
  QVBoxLayout* memory_layout_=nullptr;
};
