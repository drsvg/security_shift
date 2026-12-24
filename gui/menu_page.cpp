#include "menu_page.h"
#include "assets.h"
#include "theme.h"
#include "app_error.h"
#include <QApplication>
#include <QResizeEvent>
#include <QVBoxLayout>
using namespace std;

MenuPage::MenuPage(AppContext* context, QWidget* parent)
    : Page("bg_main", parent), ctx(context) {

    QFrame* panel = new QFrame();
    panel->setObjectName("menuPanel");
    panel->setFixedWidth(470);

    userLabel = new QLabel();
    userLabel->setObjectName("subtitle");
    statsLabel = new QLabel();
    statsLabel->setObjectName("hint");

    startButton = makeButton("Начать смену", "start");
    resultsButton = makeButton("Результаты", "results");
    libraryButton = makeButton("Библиотека сценариев", "library");
    switchUserButton = makeButton("Сменить пользователя", "user");
    exitButton = makeButton("Выход", "exit");

    QVBoxLayout* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(32, 28, 32, 28);
    layout->setSpacing(10);
    layout->addWidget(userLabel);
    layout->addWidget(statsLabel);
    layout->addSpacing(14);
    layout->addWidget(startButton);
    layout->addWidget(resultsButton);
    layout->addWidget(libraryButton);
    layout->addSpacing(10);
    layout->addWidget(switchUserButton);
    layout->addWidget(exitButton);

    placeInCenter(panel);

    connect(startButton, &QPushButton::clicked, this, [this]() { emit navigate(PAGE_SETTINGS); });
    connect(resultsButton, &QPushButton::clicked, this, [this]() { emit navigate(PAGE_PROTOCOL); });
    connect(libraryButton, &QPushButton::clicked, this, [this]() { emit navigate(PAGE_LIBRARY); });
    connect(switchUserButton, &QPushButton::clicked, this, &MenuPage::switchUser);
    connect(exitButton, &QPushButton::clicked, qApp, &QApplication::quit);
}

QPushButton* MenuPage::makeButton(const QString& text, const QString& iconName) {
    QPushButton* button = new QPushButton(text);
    button->setIcon(Assets::icon(iconName));
    button->setIconSize(QSize(28, 28));
    button->setCursor(Qt::PointingHandCursor);
    button->setMinimumHeight(46);
    return button;
}

void MenuPage::resizeEvent(QResizeEvent* event) {
    Page::resizeEvent(event);
    if (layout() != nullptr) {
        layout()->setContentsMargins(0, height() / 5, 0, 0);
    }
}

void MenuPage::onShow() {
    bool isAdmin = (ctx->currentUser.role == ROLE_ADMIN);
    userLabel->setText("Пользователь: " + qs(ctx->currentUser.login) + "  ·  "
                       + qs(roleName(ctx->currentUser.role)));
    libraryButton->setVisible(isAdmin);

    try {
        statsLabel->setText("Сценариев: " + QString::number(ctx->scenarios.count())
                            + "   Сохранённых смен: " + QString::number(ctx->results.count()));
    } catch (const AppError& e) {
        statsLabel->setText(qs(e.what()));
    }
}

void MenuPage::switchUser() {
    ctx->loggedIn = false;
    emit navigate(PAGE_LOGIN);
}
