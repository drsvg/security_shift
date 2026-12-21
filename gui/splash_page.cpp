#include "splash_page.h"
#include "assets.h"
#include "theme.h"
#include "app_error.h"
#include <QVBoxLayout>
using namespace std;

SplashPage::SplashPage(AppContext* context, QWidget* parent)
    : Page("bg_main", parent), ctx(context), shownLines(0) {
    setFocusPolicy(Qt::StrongFocus);

    logoLabel = new QLabel();
    logoLabel->setAlignment(Qt::AlignCenter);
    QPixmap logo = Assets::pixmap("logo");
    if (!logo.isNull()) {
        logoLabel->setPixmap(logo.scaledToWidth(560, Qt::SmoothTransformation));
    }

    QLabel* title = new QLabel("ТЕСТ БЕЗОПАСНОСТИ");
    title->setObjectName("bigTitle");
    title->setAlignment(Qt::AlignCenter);

    QLabel* subtitle = new QLabel("Журнал событий  ·  Смена аналитика");
    subtitle->setObjectName("subtitle");
    subtitle->setAlignment(Qt::AlignCenter);

    bootLabel = new QLabel();
    bootLabel->setObjectName("hint");
    bootLabel->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    bootLabel->setMinimumHeight(130);
    bootLabel->setMinimumWidth(460);

    promptLabel = new QLabel("Нажмите любую клавишу, чтобы продолжить");
    promptLabel->setAlignment(Qt::AlignCenter);
    promptLabel->setVisible(false);

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->addStretch(2);
    layout->addWidget(logoLabel);
    layout->addWidget(title);
    layout->addWidget(subtitle);
    layout->addSpacing(30);
    layout->addWidget(bootLabel, 0, Qt::AlignHCenter);
    layout->addStretch(2);
    layout->addWidget(promptLabel);
    layout->addSpacing(40);

    bootTimer = new QTimer(this);
    connect(bootTimer, &QTimer::timeout, this, &SplashPage::showNextLine);
    blinkTimer = new QTimer(this);
    blinkTimer->setInterval(600);
    connect(blinkTimer, &QTimer::timeout, this, [this]() {
        promptLabel->setVisible(!promptLabel->isVisible());
    });
}

void SplashPage::onShow() {
    bootLines.clear();
    bootLines << "> Проверка файлов данных ............ готово";
    try {
        bootLines << "> Сценариев в библиотеке: " + QString::number(ctx->scenarios.count());
        bootLines << "> Учётных записей: " + QString::number(ctx->users.count());
        bootLines << "> Сохранённых смен: " + QString::number(ctx->results.count());
    } catch (const AppError& e) {
        bootLines << "> Ошибка чтения файлов: " + qs(e.what());
    }
    bootLines << "> Система готова";

    shownLines = 0;
    bootLabel->setText("");
    promptLabel->setVisible(false);
    blinkTimer->stop();
    bootTimer->start(320);
    setFocus();
}

void SplashPage::showNextLine() {
    shownLines++;
    QStringList visible = bootLines.mid(0, shownLines);
    bootLabel->setText(visible.join("\n"));
    if (shownLines >= bootLines.size()) {
        finishBoot();
    }
}

void SplashPage::finishBoot() {
    bootTimer->stop();
    promptLabel->setVisible(true);
    blinkTimer->start();
}

void SplashPage::keyPressEvent(QKeyEvent*) {
    if (bootTimer->isActive()) {
        shownLines = bootLines.size();
        bootLabel->setText(bootLines.join("\n"));
        finishBoot();
        return;
    }
    blinkTimer->stop();
    emit navigate(PAGE_LOGIN);
}

void SplashPage::mousePressEvent(QMouseEvent*) {
    keyPressEvent(nullptr);
}
