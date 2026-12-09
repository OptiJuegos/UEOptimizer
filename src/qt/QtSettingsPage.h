#pragma once
#include <QWidget>
#include <filesystem>
#include <functional>
#include <string>

class QtSettingsPage : public QWidget {
public:
  using QWidget::QWidget;
  virtual bool HasChanges() const=0;
  virtual bool Preview(std::string& result,std::string* error)=0;
  virtual bool Apply(std::string* error)=0;
  virtual bool Restore(std::string* error)=0;
  virtual bool SupportsPresets() const {return false;}
  virtual bool SavePreset(const std::filesystem::path&,std::string*) {return false;}
  virtual bool LoadPreset(const std::filesystem::path&,std::string*) {return false;}
  void SetChangedCallback(std::function<void(bool)> callback) {
    changed_=std::move(callback);
    NotifyChanged();
  }
protected:
  void NotifyChanged() {
    if(changed_) changed_(HasChanges());
  }
private:
  std::function<void(bool)> changed_;
};
