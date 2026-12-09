#include "QtProfileButton.h"
#include <QLabel>
#include <QSizePolicy>
#include <QVBoxLayout>

QtProfileButton::QtProfileButton(const QString& title,
    const QString& description,QWidget* parent):QPushButton(parent) {
  setObjectName("profileButton");
  setAccessibleName(title);
  setCheckable(true);
  setAutoExclusive(true);
  setMinimumHeight(112);
  setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Preferred);
  auto* contents=new QVBoxLayout(this);
  contents->setContentsMargins(14,12,14,12);
  contents->setSpacing(7);
  contents->addStretch();
  auto* heading=new QLabel(title,this);
  heading->setObjectName("profileTitle");
  heading->setAlignment(Qt::AlignCenter);
  heading->setWordWrap(true);
  heading->setAttribute(Qt::WA_TransparentForMouseEvents);
  contents->addWidget(heading);
  auto* subtitle=new QLabel(description,this);
  subtitle->setObjectName("profileDescription");
  subtitle->setAlignment(Qt::AlignCenter);
  subtitle->setWordWrap(true);
  subtitle->setAttribute(Qt::WA_TransparentForMouseEvents);
  contents->addWidget(subtitle);
  contents->addStretch();
}
