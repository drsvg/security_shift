#include "login_page.h"
#include "theme.h"
#include "app_error.h"
#include <QVBoxLayout>
using namespace std;

LoginPage::LoginPage(AppContext* context, QWidget* parent)
    : Page("bg_main", parent), ctx(context), mode(MODE_LOGIN) {

    QFrame* panel = new QFrame();
    panel->setObjectName("panel");
    panel->setFixedWidth(470);

    titleLabel = new QLabel();
    titleLabel->setObjectName("title");
    subtitleLabel = new QLabel();
    subtitleLabel->setObjectName("subtitle");
    subtitleLabel->setWordWrap(true);

    loginEdit = new QLineEdit();
    loginEdit->setMaxLength(20);
    passwordEdit = new QLineEdit();
    passwordEdit->setEchoMode(QLineEdit::Password);
    passwordEdit->setMaxLength(64);
    repeatEdit = new QLineEdit();
    repeatEdit->setEchoMode(QLineEdit::Password);
    repeatEdit->setMaxLength(64);
    repeatLabel = new QLabel("Повтор пароля");

    showPassword = new QCheckBox("Показать пароль");

    messageLabel = new QLabel();
    messageLabel->setWordWrap(true);
    messageLabel->setMinimumHeight(40);

    mainButton = new QPushButton();
    switchButton = new QPushButton();
    switchButton->setObjectName("link");
    switchButton->setCursor(Qt::PointingHandCursor);

    QVBoxLayout* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(32, 28, 32, 24);
    layout->setSpacing(8);
    layout->addWidget(titleLabel);
    layout->addWidget(subtitleLabel);
    layout->addSpacing(14);
    layout->addWidget(new QLabel("Логин"));
    layout->addWidget(loginEdit);
    layout->addSpacing(4);
    layout->addWidget(new QLabel("Пароль"));
    layout->addWidget(passwordEdit);
    layout->addSpacing(4);
    layout->addWidget(repeatLabel);
    layout->addWidget(repeatEdit);
    layout->addWidget(showPassword);
    layout->addWidget(messageLabel);
    layout->addWidget(mainButton);
    layout->addWidget(switchButton, 0, Qt::AlignHCenter);

    placeInCenter(panel);

    connect(mainButton, &QPushButton::clicked, this, &LoginPage::submit);
    connect(switchButton, &QPushButton::clicked, this, &LoginPage::switchMode);
    connect(showPassword, &QCheckBox::toggled, this, &LoginPage::togglePassword);
    connect(loginEdit, &QLineEdit::returnPressed, this, [this]() { passwordEdit->setFocus(); });
    connect(passwordEdit, &QLineEdit::returnPressed, this, [this]() {
        if (repeatEdit->isVisible()) {
            repeatEdit->setFocus();
        } else {
            submit();
        }
    });
    connect(repeatEdit, &QLineEdit::returnPressed, this, &LoginPage::submit);
}

void LoginPage::onShow() {
    try {
        setMode(ctx->auth.hasUsers() ? MODE_LOGIN : MODE_FIRST_RUN);
    } catch (const AppError& e) {
        setMode(MODE_LOGIN);
        showError(qs(e.what()));
    }
    loginEdit->clear();
    passwordEdit->clear();
    repeatEdit->clear();
    showPassword->setChecked(false);
    loginEdit->setFocus();
}

void LoginPage::setMode(Mode newMode) {
    mode = newMode;
    messageLabel->clear();
    passwordEdit->clear();
    repeatEdit->clear();

    bool needRepeat = (mode != MODE_LOGIN);
    repeatLabel->setVisible(needRepeat);
    repeatEdit->setVisible(needRepeat);

    if (mode == MODE_FIRST_RUN) {
        titleLabel->setText("Первый запуск");
        subtitleLabel->setText("Пользователей пока нет. Создайте учётную запись администратора.");
        mainButton->setText("Создать администратора");
        switchButton->setVisible(false);
    } else if (mode == MODE_REGISTER) {
        titleLabel->setText("Регистрация");
        subtitleLabel->setText("Создание учётной записи аналитика.");
        mainButton->setText("Зарегистрироваться");
        switchButton->setText("Назад ко входу");
        switchButton->setVisible(true);
    } else {
        titleLabel->setText("Вход в систему");
        subtitleLabel->setText("Введите логин и пароль.");
        mainButton->setText("Войти");
        switchButton->setText("Регистрация нового аналитика");
        switchButton->setVisible(true);
    }
}

void LoginPage::showError(const QString& text) {
    messageLabel->setStyleSheet("color: " + COLOR_RED + ";");
    messageLabel->setText(text);
}

void LoginPage::showInfo(const QString& text) {
    messageLabel->setStyleSheet("color: " + COLOR_GREEN + ";");
    messageLabel->setText(text);
}

void LoginPage::togglePassword(bool visible) {
    QLineEdit::EchoMode echo = visible ? QLineEdit::Normal : QLineEdit::Password;
    passwordEdit->setEchoMode(echo);
    repeatEdit->setEchoMode(echo);
}

void LoginPage::switchMode() {
    setMode(mode == MODE_LOGIN ? MODE_REGISTER : MODE_LOGIN);
    loginEdit->setFocus();
}

void LoginPage::finishLogin(const User& user) {
    ctx->currentUser = user;
    ctx->loggedIn = true;
    emit navigate(PAGE_MENU);
}

void LoginPage::submit() {
    string login = loginEdit->text().toStdString();
    string password = passwordEdit->text().toStdString();

    try {
        if (mode == MODE_LOGIN) {
            User user = ctx->auth.login(login, password);
            finishLogin(user);
            return;
        }

        if (password != repeatEdit->text().toStdString()) {
            throw ValidationError("Пароли не совпадают");
        }

        if (mode == MODE_FIRST_RUN) {
            ctx->auth.registerUser(login, password, ROLE_ADMIN);
            User user = ctx->auth.login(login, password);
            finishLogin(user);
        } else {
            ctx->auth.registerUser(login, password, ROLE_ANALYST);
            QString name = loginEdit->text().toLower();
            setMode(MODE_LOGIN);
            loginEdit->setText(name);
            passwordEdit->setFocus();
            showInfo("Учётная запись создана. Теперь можно войти.");
        }
    } catch (const AppError& e) {
        showError(qs(e.what()));
        passwordEdit->clear();
        repeatEdit->clear();
    }
}
