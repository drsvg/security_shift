#include "widgets.h"
#include <QHBoxLayout>
#include <QPushButton>
using namespace std;

QWidget* spinWithButtons(QSpinBox* spin) {
    spin->setButtonSymbols(QAbstractSpinBox::NoButtons);

    QPushButton* minus = new QPushButton("−");
    QPushButton* plus = new QPushButton("+");
    minus->setObjectName("step");
    plus->setObjectName("step");
    minus->setCursor(Qt::PointingHandCursor);
    plus->setCursor(Qt::PointingHandCursor);
    QObject::connect(minus, &QPushButton::clicked, spin, &QSpinBox::stepDown);
    QObject::connect(plus, &QPushButton::clicked, spin, &QSpinBox::stepUp);

    QWidget* box = new QWidget();
    QHBoxLayout* row = new QHBoxLayout(box);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(6);
    row->addWidget(spin, 1);
    row->addWidget(minus);
    row->addWidget(plus);
    return box;
}
