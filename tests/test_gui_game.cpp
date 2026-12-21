#include <QApplication>
#include <QDir>
#include <QLabel>
#include <QPushButton>
#include <QCheckBox>
#include <QShortcut>
#include <QTableWidget>
#include <QTextBrowser>
#include <QTimer>
#include <QThread>
#include <QStackedWidget>
#include <iostream>
#include "main_window.h"
#include "game_page.h"
#include "theme.h"
#include "app_error.h"
using namespace std;

int passed = 0, failed = 0;
void check(bool c, const string& t) {
    if (c) { passed++; cout << "  [пройден] " << t << endl; }
    else { failed++; cout << "  [ПРОВАЛ]  " << t << endl; }
}

QPushButton* button(QWidget* page, const QString& text) {
    foreach (QPushButton* b, page->findChildren<QPushButton*>()) if (b->text() == text) return b;
    return nullptr;
}
QPushButton* buttonEnding(QWidget* page, const QString& end) {
    foreach (QPushButton* b, page->findChildren<QPushButton*>()) if (b->text().endsWith(end)) return b;
    return nullptr;
}
QString allText(QWidget* page) {
    QString s;
    foreach (QLabel* l, page->findChildren<QLabel*>()) s += l->text() + "|";
    return s;
}
int current(MainWindow& w, QStackedWidget* st) {
    for (int i = 0; i < PAGE_COUNT; i++) if (st->currentWidget() == w.page(i)) return i;
    return -1;
}

void autoClick(const QString& text) {
    QTimer::singleShot(150, [text]() {
        QWidget* m = QApplication::activeModalWidget();
        if (m == nullptr) return;
        foreach (QPushButton* b, m->findChildren<QPushButton*>()) {
            if (b->text() == text) { b->click(); return; }
        }
        m->close();
    });
}

int typeButtonsEnabled(QWidget* page) {
    int n = 0;
    for (int t = 1; t <= 6; t++) {
        QPushButton* b = buttonEnding(page, qs(incidentTypeName(t)));
        if (b != nullptr && b->isEnabled()) n++;
    }
    return n;
}

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setFont(Theme::baseFont());
    app.setStyleSheet(Theme::styleSheet());
    QString dir = "test_gui_game_data";
    QDir(dir).removeRecursively();
    QDir().mkpath(dir);

    AppContext ctx(dir.toStdString());
    ctx.prepareFiles();
    ctx.auth.registerUser("admin", "secret123", ROLE_ADMIN);
    ctx.currentUser = ctx.auth.login("admin", "secret123");
    MainWindow w(&ctx);
    w.show();
    QStackedWidget* st = w.findChild<QStackedWidget*>();

    ShiftSettings settings = makePreset(2);
    settings.seed = 777;

    cout << "Обычная смена" << endl;
    ctx.startShift(settings, false);
    w.showPage(PAGE_GAME);
    GamePage* game = dynamic_cast<GamePage*>(w.page(PAGE_GAME));
    QTableWidget* table = game->findChild<QTableWidget*>();
    check(button(game, "Пауза") == nullptr || button(game, "Пауза")->isHidden(), "в обычной смене кнопки паузы нет");
    check(table->rowCount() == 0, "в начале журнал пуст");

    game->step(20000);
    check(table->rowCount() == ctx.shift.session.visibleLineCount() && table->rowCount() > 0,
          "за 20 секунд в таблице появились строки журнала");
    QLabel* clock = game->findChild<QLabel*>("clock");
    check(clock->text() == "04:40", "осталось 04:40");

    table->setCurrentCell(0, 0);
    check(typeButtonsEnabled(game) == 6, "строка выбрана: все шесть причин доступны");
    buttonEnding(game, "Сканирование портов")->click();
    check(ctx.shift.session.isMarked(1) && ctx.shift.session.markedType(1) == TYPE_PORT_SCAN, "строка 1 отмечена причиной «Сканирование портов»");
    check(table->item(0, 5)->text().contains("Сканирование портов"), "причина видна в колонке «Отметка»");
    check(allText(game).contains("Отметок: 1"), "счётчик отметок: 1");
    check(typeButtonsEnabled(game) == 0, "отмеченную строку повторно отметить нельзя (кнопки отключены)");

    table->setCurrentCell(1, 0);
    foreach (QShortcut* sc, game->findChildren<QShortcut*>()) {
        if (sc->key() == QKeySequence(Qt::Key_3)) emit sc->activated();
    }
    check(ctx.shift.session.markedType(2) == TYPE_SQL_INJECTION, "клавиша 3 отметила строку 2 как «SQL-инъекция»");

    table->setCurrentCell(-1, -1);
    foreach (QShortcut* sc, game->findChildren<QShortcut*>()) {
        if (sc->key() == QKeySequence(Qt::Key_1)) emit sc->activated();
    }
    check(allText(game).contains("Сначала выберите строку") && ctx.shift.session.getMarks().size() == 2,
          "без выбранной строки отметка не ставится, есть подсказка");

    cout << "Подсветка адреса" << endl;
    game->step(210000);  
    const Journal& journal = ctx.shift.session.getJournal();
    int a = -1, b = -1, other = -1;
    for (int i = 2; i < table->rowCount() && b == -1; i++) {
        for (int j = i + 1; j < table->rowCount(); j++) {
            if (journal.lines[i].ip == journal.lines[j].ip) { a = i; b = j; break; }
        }
    }
    for (int k = 2; k < table->rowCount(); k++) {
        if (journal.lines[k].ip != journal.lines[a].ip) { other = k; break; }
    }
    check(a >= 0 && other >= 0, "в журнале есть строки с одним адресом");
    table->setCurrentCell(a, 0);
    check(table->item(b, 0)->background().color().alpha() > 0, "строка с тем же адресом подсвечена");
    check(table->item(other, 0)->background().color().alpha() == 0, "строка с другим адресом не подсвечена");
    game->findChild<QCheckBox*>()->setChecked(false);
    check(table->item(b, 0)->background().color().alpha() == 0, "переключатель отключает подсветку");

    cout << "Итоги и сохранение" << endl;
    game->step(100000);  
    check(current(w, st) == PAGE_RESULT && ctx.shift.hasResult, "по окончании времени открылись итоги");
    Page* result = w.page(PAGE_RESULT);
    check(allText(result).contains("СМЕНА ЗАВЕРШЕНА") && allText(result).contains("Seed: 777"), "заголовок и seed на экране итогов");
    check(allText(result).contains(QString::number(ctx.shift.result.score)), "очки на экране совпадают с подсчётом");
    check(button(result, "Сохранить\nрезультаты")->isEnabled(), "кнопка сохранения доступна");

    button(result, "Сохранить\nрезультаты")->click();
    check(ctx.results.count() == 1 && ctx.results.get(0).seed == 777u, "результат записан в протокол");
    check(string(ctx.results.get(0).login) == "admin" && ctx.results.get(0).score == ctx.shift.result.score,
          "в протоколе верные игрок и очки");
    check(button(result, "Сохранено") != nullptr && !button(result, "Сохранено")->isEnabled(), "после записи кнопка отключена");
    bool caught = false;
    try { ctx.saveShiftResult(); } catch (const ValidationError& e) { caught = true; }
    check(caught && ctx.results.count() == 1, "повторная запись той же смены отклонена");

    button(result, "Выход")->click();
    check(current(w, st) == PAGE_MENU, "после сохранения выход без вопросов");

    cout << "Досрочное завершение и выход без сохранения" << endl;
    ctx.startShift(settings, false);
    w.showPage(PAGE_GAME);
    game->step(30000);
    autoClick("Нет");
    button(game, "Завершить смену")->click();
    check(current(w, st) == PAGE_GAME, "ответ «Нет» оставляет смену идти");
    autoClick("Да");
    button(game, "Завершить смену")->click();
    check(current(w, st) == PAGE_RESULT && ctx.shift.session.isFinished(), "досрочное завершение открыло итоги");

    autoClick("Нет");
    button(result, "Выход")->click();
    check(current(w, st) == PAGE_RESULT, "выход без сохранения: ответ «Нет» оставляет на итогах");
    autoClick("Да");
    button(result, "Выход")->click();
    check(current(w, st) == PAGE_MENU && ctx.results.count() == 1, "ответ «Да»: выход, в протокол ничего не попало");

    cout << "Разбор смены" << endl;
    ctx.startShift(settings, false);
    w.showPage(PAGE_GAME);
    game->step(500000);
    check(current(w, st) == PAGE_RESULT, "смена без отметок закончилась по времени");
    button(result, "Разбор смены")->click();
    check(current(w, st) == PAGE_REVIEW, "открыт разбор смены");
    QString review = w.page(PAGE_REVIEW)->findChild<QTextBrowser*>()->toPlainText();
    check(review.contains("Инцидент №1") && review.contains("Пропущен"), "в разборе перечислены пропущенные инциденты");
    check(review.contains(qs(ctx.shift.session.getJournal().incidents[0].name)), "в разборе есть название сценария");
    button(w.page(PAGE_REVIEW), "Назад к итогам")->click();
    check(current(w, st) == PAGE_RESULT, "«Назад к итогам» возвращает к статистике");
    autoClick("Да");
    button(result, "Выход")->click();

    cout << "Тренировка" << endl;
    ctx.startShift(settings, true);
    w.showPage(PAGE_GAME);
    QPushButton* pause = button(game, "Пауза");
    check(pause != nullptr && !pause->isHidden(), "в тренировке есть кнопка паузы");
    pause->click();
    check(button(game, "Продолжить") != nullptr, "после нажатия: «Продолжить»");
    QThread::msleep(200);
    QMetaObject::invokeMethod(game, "onTick");
    check(ctx.shift.session.elapsedMs_() == 0, "на паузе игровое время стоит");
    button(game, "Продолжить")->click();
    QThread::msleep(200);
    QMetaObject::invokeMethod(game, "onTick");
    check(ctx.shift.session.elapsedMs_() >= 100, "после паузы время идёт");

    game->step(500000);
    check(allText(result).contains("ТРЕНИРОВКА ЗАВЕРШЕНА"), "итоги тренировки так и называются");
    check(button(result, "Не сохраняется") != nullptr && !button(result, "Не сохраняется")->isEnabled(), "сохранить тренировку нельзя");
    caught = false;
    try { ctx.saveShiftResult(); } catch (const ValidationError& e) { caught = true; }
    check(caught && ctx.results.count() == 1, "программа тоже не записывает тренировку");
    button(result, "Выход")->click();
    check(current(w, st) == PAGE_MENU, "выход из тренировки без вопросов");

    cout << endl << "Итог: пройдено " << passed << ", провалено " << failed << endl;
    return failed == 0 ? 0 : 1;
}