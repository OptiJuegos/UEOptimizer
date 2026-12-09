#include "../QtJumpSlider.h"
#include <QApplication>
#include <QMouseEvent>
#include <QWheelEvent>
#include <iostream>

namespace {
bool Check(bool ok,const char* description) {
  if(!ok)std::cerr<<"Qt jump slider FAIL: "<<description<<"\n";
  return ok;
}
void Mouse(QtJumpSlider& slider,QEvent::Type type,int x,int y,
           Qt::MouseButton button,Qt::MouseButtons buttons) {
  QMouseEvent event(type,QPointF(x,y),button,buttons,Qt::NoModifier);
  QApplication::sendEvent(&slider,&event);
}
void Click(QtJumpSlider& slider,int x) {
  const int y=slider.height()/2;
  Mouse(slider,QEvent::MouseButtonPress,x,y,Qt::LeftButton,Qt::LeftButton);
  Mouse(slider,QEvent::MouseButtonRelease,x,y,Qt::LeftButton,Qt::NoButton);
}
void Drag(QtJumpSlider& slider,int first,int last) {
  const int y=slider.height()/2;
  Mouse(slider,QEvent::MouseButtonPress,first,y,Qt::LeftButton,Qt::LeftButton);
  Mouse(slider,QEvent::MouseMove,last,y,Qt::NoButton,Qt::LeftButton);
  Mouse(slider,QEvent::MouseButtonRelease,last,y,Qt::LeftButton,Qt::NoButton);
}
}

int main(int argc,char** argv) {
  QApplication app(argc,argv);
  QtJumpSlider slider(Qt::Horizontal);
  slider.setRange(0,100);
  slider.setPageStep(1); // A native QSlider would move only one step on track click.
  slider.setValue(25);
  slider.resize(500,32);
  slider.show();
  QApplication::processEvents();

  Click(slider,slider.width()-2);
  if(!Check(slider.value()==100,
            "Click on right track edge must jump immediately to maximum"))
    return 1;
  Click(slider,1);
  if(!Check(slider.value()==0,
            "Click on left track edge must jump immediately to minimum"))
    return 1;
  Click(slider,slider.width()/2);
  if(!Check(slider.value()>=49 && slider.value()<=51,
            "Click on center of track must select approximately 50 percent"))
    return 1;
  const int previous=slider.value();
  QWheelEvent wheel(QPointF(slider.width()/2,slider.height()/2),
                    QPointF(slider.width()/2,slider.height()/2),
                    QPoint(0,0),QPoint(0,120),Qt::NoButton,
                    Qt::NoModifier,Qt::NoScrollPhase,false);
  QApplication::sendEvent(&slider,&wheel);
  if(!Check(!wheel.isAccepted() && slider.value()==previous,
            "Wheel must not change slider value and must remain unhandled"))
    return 1;
  Drag(slider,slider.width()/2,slider.width()-2);
  if(!Check(slider.value()>=95 && !slider.isSliderDown(),
            "Dragging the native handle must still work"))
    return 1;
  Drag(slider,5,slider.width()*3/4);
  if(!Check(slider.value()>=70 && slider.value()<=80 &&
            !slider.isSliderDown(),
            "Track click followed by a drag must follow the pointer"))
    return 1;

  slider.setRange(50,100);
  slider.setInvertedAppearance(false);
  Click(slider,1);
  if(!Check(slider.value()==50,
            "Range minimum can differ from zero")) return 1;
  Click(slider,slider.width()-2);
  if(!Check(slider.value()==100,
            "Range maximum can differ from 100"))return 1;
  slider.setInvertedAppearance(true);
  Click(slider,1);
  if(!Check(slider.value()==100,
            "Inverted appearance must honor the native slider direction"))
    return 1;
  Click(slider,slider.width()-2);
  if(!Check(slider.value()==50,
            "Inverted appearance must reverse the right edge"))
    return 1;
  std::cout<<"Qt jump slider PASS (wheel ignored, exact track clicks, "
              "native handle drag, track drag, ranges and inversion)\n";
  return 0;
}
