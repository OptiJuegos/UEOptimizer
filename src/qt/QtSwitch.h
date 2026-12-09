#pragma once
#include <QAbstractButton>

class QtSwitch : public QAbstractButton {
public:
  explicit QtSwitch(QWidget* parent=nullptr);
  QSize sizeHint() const override;
protected:
  void paintEvent(QPaintEvent* event) override;
};
