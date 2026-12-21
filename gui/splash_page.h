#ifndef SPLASH_PAGE_H
#define SPLASH_PAGE_H

#include <QLabel>
#include <QTimer>
#include <QStringList>
#include "page.h"
#include "app_context.h"
using namespace std;

class SplashPage : public Page {
    Q_OBJECT

private:
    AppContext* ctx;
    QLabel* logoLabel;
    QLabel* bootLabel;
    QLabel* promptLabel;
    QTimer* bootTimer;
    QTimer* blinkTimer;
    QStringList bootLines;
    int shownLines;

    void showNextLine();
    void finishBoot();

protected:
    void keyPressEvent(QKeyEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

public:
    SplashPage(AppContext* context, QWidget* parent = nullptr);
    void onShow() override;
};

#endif
