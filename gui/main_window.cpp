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
using namespace std;

MainWindow::MainWindow(AppContext* context, QWidget* parent)
    : QMainWindow(parent), ctx(context) {
    setWindowTitle("Тест безопасности");
    resize(1280, 720);
    setMinimumSize(1000, 640);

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
    showPage(PAGE_SPLASH);
}

Page* MainWindow::page(int id) {
    return pages[id];
}

void MainWindow::showPage(int id) {
    stack->setCurrentWidget(pages[id]);
    pages[id]->onShow();
}
