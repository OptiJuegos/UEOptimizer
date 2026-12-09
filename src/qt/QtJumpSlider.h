#pragma once

#include <QMouseEvent>
#include <QSlider>
#include <QStyle>
#include <QStyleOptionSlider>
#include <QWheelEvent>

// Shared slider behavior for all OptiUE pages:
// - The mouse wheel belongs to the containing scroll area, not to a slider.
// - Clicking the track jumps to the absolute position instead of pageStep.
// - The handle still supports normal dragging and the keyboard still works.
class QtJumpSlider final : public QSlider {
public:
  explicit QtJumpSlider(Qt::Orientation orientation,QWidget* parent=nullptr)
    :QSlider(orientation,parent) {}

protected:
  void wheelEvent(QWheelEvent* event) override {
    event->ignore(); // Allow parent scroll areas to handle the wheel.
  }

  void mousePressEvent(QMouseEvent* event) override {
    if(event->button()!=Qt::LeftButton || !isEnabled()) {
      QSlider::mousePressEvent(event);
      return;
    }
    QStyleOptionSlider option;
    initStyleOption(&option);
    const QRect handle=style()->subControlRect(
      QStyle::CC_Slider,&option,QStyle::SC_SliderHandle,this);
    if(handle.contains(event->pos())) {
      QSlider::mousePressEvent(event); // Preserve native handle drag.
      return;
    }
    draggingFromTrack_=true;
    setFocus(Qt::MouseFocusReason);
    setSliderDown(true);
    setValue(ValueAt(event->pos()));
    event->accept();
  }

  void mouseMoveEvent(QMouseEvent* event) override {
    if(!draggingFromTrack_) {
      QSlider::mouseMoveEvent(event);
      return;
    }
    if(event->buttons() & Qt::LeftButton)
      setValue(ValueAt(event->pos()));
    event->accept();
  }

  void mouseReleaseEvent(QMouseEvent* event) override {
    if(!draggingFromTrack_ || event->button()!=Qt::LeftButton) {
      QSlider::mouseReleaseEvent(event);
      return;
    }
    setValue(ValueAt(event->pos()));
    setSliderDown(false);
    draggingFromTrack_=false;
    event->accept();
  }

private:
  int ValueAt(const QPoint& point) const {
    QStyleOptionSlider option;
    initStyleOption(&option);
    const QRect groove=style()->subControlRect(
      QStyle::CC_Slider,&option,QStyle::SC_SliderGroove,this);
    const QRect handle=style()->subControlRect(
      QStyle::CC_Slider,&option,QStyle::SC_SliderHandle,this);
    const bool horizontal=orientation()==Qt::Horizontal;
    const int start=horizontal?groove.x():groove.y();
    const int travel=(horizontal?groove.width():groove.height())-
                     (horizontal?handle.width():handle.height());
    const int coordinate=(horizontal?point.x():point.y())-start-
                         (horizontal?handle.width():handle.height())/2;
    return QStyle::sliderValueFromPosition(minimum(),maximum(),
      coordinate,qMax(0,travel),option.upsideDown);
  }
  bool draggingFromTrack_=false;
};
