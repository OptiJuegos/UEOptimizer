#pragma once
#include <QPushButton>

class QtProfileButton : public QPushButton {
public:
  QtProfileButton(const QString& title,const QString& description,
                  QWidget* parent=nullptr);
};
