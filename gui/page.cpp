#include "page.h"
#include "assets.h"
#include "theme.h"
#include <QPainter>
#include <QVBoxLayout>
#include <QHBoxLayout>
using namespace std;

Page::Page(const QString& background, QWidget* parent)
    : QWidget(parent), backgroundName(background) {
}

void Page::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.fillRect(rect(), QColor(COLOR_BACKGROUND));

    QPixmap bg = Assets::pixmap(backgroundName);
    if (!bg.isNull()) {
        QPixmap scaled = bg.scaled(size(), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
        int x = (width() - scaled.width()) / 2;
        int y = (height() - scaled.height()) / 2;
        p.drawPixmap(x, y, scaled);
        p.fillRect(rect(), QColor(5, 10, 7, 110));   
        return;
    }

    QRadialGradient glow(QPointF(width() / 2.0, 0), width() * 0.8);
    glow.setColorAt(0, QColor(0, 255, 102, 38));
    glow.setColorAt(1, QColor(0, 255, 102, 0));
    p.fillRect(rect(), glow);

    p.setPen(QColor(0, 255, 102, 14));
    for (int x = 0; x < width(); x += 48) {
        p.drawLine(x, 0, x, height());
    }
    for (int y = 0; y < height(); y += 48) {
        p.drawLine(0, y, width(), y);
    }
}

void Page::placeInCenter(QWidget* panel) {
    QVBoxLayout* outer = new QVBoxLayout(this);
    QHBoxLayout* row = new QHBoxLayout();
    row->addStretch();
    row->addWidget(panel);
    row->addStretch();
    outer->addStretch();
    outer->addLayout(row);
    outer->addStretch();
}
