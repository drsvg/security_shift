#include "main_window.h"
#include "splash_page.h"
#include "login_page.h"
#include "menu_page.h"
#include "settings_page.h"
#include "game_page.h"
#include "result_page.h"
#include "review_page.h"
#include "protocol_page.h"
#include "library_page.h"
#include "assets.h"
#include <QPainter>
#include <QPixmap>
using namespace std;

class ForegroundOverlay : public QWidget {
private:
    QPixmap original;
    QPixmap scaled;

public:
    ForegroundOverlay(QWidget* parent) : QWidget(parent) {
        original = Assets::pixmap("fg");
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setAttribute(Qt::WA_NoSystemBackground);
        setFocusPolicy(Qt::NoFocus);
    }

protected:
    void paintEvent(QPaintEvent*) override {
        if (original.isNull()) {
            return;
        }

        if (scaled.size() != size()) {
            scaled = original.scaled(size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        }
        QPainter painter(this);
        painter.drawPixmap(0, 0, scaled);
    }
};

MainWindow::MainWindow(AppContext* context, QWidget* parent)
    : QMainWindow(parent), ctx(context) {
    setWindowTitle("Тест безопасности");
    resize(1280, 720);
    setMinimumSize(1180, 680);
    
    stack = new QStackedWidget();
    setCentralWidget(stack);

    pages.push_back(new SplashPage(ctx));
    pages.push_back(new LoginPage(ctx));
    pages.push_back(new MenuPage(ctx));
    pages.push_back(new SettingsPage(ctx));
    pages.push_back(new GamePage(ctx));
    pages.push_back(new ResultPage(ctx));
    pages.push_back(new ReviewPage(ctx));
    pages.push_back(new ProtocolPage(ctx));
    pages.push_back(new LibraryPage(ctx));

    for (size_t i = 0; i < pages.size(); i++) {
        stack->addWidget(pages[i]);
        connect(pages[i], &Page::navigate, this, &MainWindow::showPage);
    }

    foreground = new ForegroundOverlay(this);
    foreground->setGeometry(0, 0, width(), height());
    foreground->raise();

    showPage(PAGE_SPLASH);
}

void MainWindow::resizeEvent(QResizeEvent* event) {
    QMainWindow::resizeEvent(event);
    foreground->setGeometry(0, 0, width(), height());
    foreground->raise();
}

Page* MainWindow::page(int id) {
    return pages[id];
}

void MainWindow::showPage(int id) {
    stack->setCurrentWidget(pages[id]);
    pages[id]->onShow();
}
