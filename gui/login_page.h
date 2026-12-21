#ifndef LOGIN_PAGE_H
#define LOGIN_PAGE_H

#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QCheckBox>
#include "page.h"
#include "app_context.h"
using namespace std;

class LoginPage : public Page {
    Q_OBJECT

private:
    enum Mode { MODE_LOGIN, MODE_REGISTER, MODE_FIRST_RUN };

    AppContext* ctx;
    Mode mode;

    QLabel* titleLabel;
    QLabel* subtitleLabel;
    QLabel* messageLabel;
    QLabel* repeatLabel;
    QLineEdit* loginEdit;
    QLineEdit* passwordEdit;
    QLineEdit* repeatEdit;
    QCheckBox* showPassword;
    QPushButton* mainButton;
    QPushButton* switchButton;

    void setMode(Mode newMode);
    void showError(const QString& text);
    void showInfo(const QString& text);
    void finishLogin(const User& user);

private slots:
    void submit();
    void switchMode();
    void togglePassword(bool visible);

public:
    LoginPage(AppContext* context, QWidget* parent = nullptr);
    void onShow() override;
};

#endif
