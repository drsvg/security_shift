#include <QApplication>
#include <QDir>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QCheckBox>
#include <QTimer>
#include <QStackedWidget>
#include <iostream>
#include "main_window.h"
#include "theme.h"
using namespace std;

int passed = 0, failed = 0;
void check(bool c, const string& t) { if (c) { passed++; cout << "  [пройден] " << t << endl; } else { failed++; cout << "  [ПРОВАЛ]  " << t << endl; } }

QPushButton* button(QWidget* page, const QString& text) {
    foreach (QPushButton* b, page->findChildren<QPushButton*>()) if (b->text() == text) return b;
    return nullptr;
}
QList<QLineEdit*> edits(QWidget* page) { return page->findChildren<QLineEdit*>(); }
QString allText(QWidget* page) {
    QString s; foreach (QLabel* l, page->findChildren<QLabel*>()) s += l->text() + "|"; return s;
}
int current(MainWindow& w, QStackedWidget* st) { for (int i = 0; i < PAGE_COUNT; i++) if (st->currentWidget() == w.page(i)) return i; return -1; }

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setFont(Theme::baseFont()); app.setStyleSheet(Theme::styleSheet());
    QString dir = "test_gui_flow_data"; QDir(dir).removeRecursively(); QDir().mkpath(dir);
    AppContext ctx(dir.toStdString()); ctx.prepareFiles();
    MainWindow w(&ctx); w.show();
    QStackedWidget* st = w.findChild<QStackedWidget*>();

    Page* login = w.page(PAGE_LOGIN);
    w.showPage(PAGE_LOGIN);
    QList<QLineEdit*> e = edits(login);  
    QPushButton* main = button(login, "Создать администратора");
    check(main != nullptr, "первый запуск: кнопка «Создать администратора»");

    e[0]->setText("Admin1"); e[1]->setText("abc"); e[2]->setText("abc"); main->click();
    check(allText(login).contains("Пароль: от 6") && current(w, st) == PAGE_LOGIN, "короткий пароль: сообщение, экран прежний");
    e[1]->setText("secret123"); e[2]->setText("другой"); main->click();
    check(allText(login).contains("Пароли не совпадают"), "разные пароли: сообщение");
    e[0]->setText("admin1"); e[1]->setText("secret123"); e[2]->setText("secret123"); main->click();
    check(current(w, st) == PAGE_MENU && ctx.currentUser.role == ROLE_ADMIN, "администратор создан, открыто меню");

    Page* menu = w.page(PAGE_MENU);
    check(allText(menu).contains("Администратор"), "в меню указана роль");
    check(!button(menu, "Библиотека сценариев")->isHidden(), "администратор видит библиотеку сценариев");

    button(menu, "Сменить пользователя")->click();
    check(current(w, st) == PAGE_LOGIN && button(login, "Войти") != nullptr, "смена пользователя: экран входа");
    e = edits(login);
    e[0]->setText("admin1"); e[1]->setText("wrong"); button(login, "Войти")->click();
    check(allText(login).contains("Неверный логин или пароль") && current(w, st) == PAGE_LOGIN, "неверный пароль отклонён");
    e[0]->setText("nobody"); e[1]->setText("secret123"); button(login, "Войти")->click();
    check(allText(login).contains("Неверный логин или пароль"), "неверный логин: то же сообщение");

    button(login, "Регистрация нового аналитика")->click();
    check(button(login, "Зарегистрироваться") != nullptr, "режим регистрации");
    e[0]->setText("admin1"); e[1]->setText("secret123"); e[2]->setText("secret123"); button(login, "Зарегистрироваться")->click();
    check(allText(login).contains("уже существует"), "повторный логин отклонён");
    e[0]->setText("analyst1"); e[1]->setText("pass1234"); e[2]->setText("pass1234"); button(login, "Зарегистрироваться")->click();
    check(button(login, "Войти") != nullptr && allText(login).contains("можно войти"), "аналитик создан, возврат ко входу");
    check(ctx.users.count() == 2, "в файле две учётные записи");
    e[0]->setText("analyst1"); e[1]->setText("pass1234"); button(login, "Войти")->click();
    check(current(w, st) == PAGE_MENU && ctx.currentUser.role == ROLE_ANALYST, "аналитик вошёл");
    check(button(menu, "Библиотека сценариев")->isHidden(), "аналитик не видит библиотеку сценариев");

    Page* settings = w.page(PAGE_SETTINGS);
    button(menu, "Начать смену")->click();
    check(current(w, st) == PAGE_SETTINGS, "переход к параметрам смены");
    button(settings, "Трудный")->click();
    check(button(settings, "Трудный")->isChecked() && !button(settings, "Обычный")->isChecked(), "выбран уровень «Трудный»");
    QPushButton* plus = nullptr;
    foreach (QPushButton* b, settings->findChildren<QPushButton*>()) if (b->text() == "−") { plus = b; break; }
    plus->click();
    check(!button(settings, "Трудный")->isChecked(), "ручная правка снимает выбор уровня");

    button(settings, "Назад")->click();
    check(current(w, st) == PAGE_MENU, "кнопка «Назад» возвращает в меню");

    button(menu, "Начать смену")->click();
    QLineEdit* seedEdit = nullptr;
    foreach (QLineEdit* le, edits(settings)) if (le->placeholderText() == "случайный") seedEdit = le;
    seedEdit->setText("282736272");
    button(settings, "Начать смену")->click();
    check(current(w, st) == PAGE_GAME, "«Начать смену» открывает игровой экран");
    check(ctx.shift.settings.seed == 282736272u && !ctx.shift.training, "смена запущена с введённым seed, не тренировка");

    cout << endl << "Итог: пройдено " << passed << ", провалено " << failed << endl;
    return failed == 0 ? 0 : 1;
}