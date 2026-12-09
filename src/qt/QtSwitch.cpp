#include "QtSwitch.h"
#include <QPainter>

QtSwitch::QtSwitch(QWidget* parent):QAbstractButton(parent) {
  setCheckable(true);
  setCursor(Qt::PointingHandCursor);
  setFixedSize(44,24);
}

QSize QtSwitch::sizeHint() const {return QSize(44,24);}

void QtSwitch::paintEvent(QPaintEvent*) {
  QPainter painter(this);
  painter.setRenderHint(QPainter::Antialiasing);
  const QColor outline(isChecked()?"#70b7a8":"#61736d");
  const QColor fill(isChecked()?"#3b8178":"#485952");
  painter.setPen(QPen(outline,1));
  painter.setBrush(fill);
  painter.drawRoundedRect(QRectF(0.5,2.5,43,19),10,10);
  painter.setPen(Qt::NoPen);
  painter.setBrush(QColor("#f0f7f3"));
  painter.drawEllipse(QRectF(isChecked()?24:4,5,16,16));
}
