#include <QApplication>
#include <QDir>
#include <QLabel>
#include <QLineEdit>
#include <QComboBox>
#include <QSpinBox>
#include <QCheckBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QTimer>
#include <QStackedWidget>
#include <functional>
#include <set>
#include <cstdio>
#include <iostream>
#include "main_window.h"
#include "scenario_dialog.h"
#include "query.h"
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
QString allText(QWidget* page) {
    QString s;
    foreach (QLabel* l, page->findChildren<QLabel*>()) s += l->text() + "|";
    return s;
}
int current(MainWindow& w, QStackedWidget* st) {
    for (int i = 0; i < PAGE_COUNT; i++) if (st->currentWidget() == w.page(i)) return i;
    return -1;
}

void withModal(int delayMs, function<void(QWidget*)> action) {
    QTimer::singleShot(delayMs, [action]() {
        QWidget* m = QApplication::activeModalWidget();
        if (m != nullptr) action(m);
    });
}
void autoClick(const QString& text) {
    withModal(150, [text](QWidget* m) {
        foreach (QPushButton* b, m->findChildren<QPushButton*>()) {
            if (b->text() == text) { b->click(); return; }
        }
        m->close();
    });
}

int idAt(QTableWidget* t, int row) { return t->item(row, 0)->text().toInt(); }

int addRecord(AppContext& ctx, const string& login, long long time, unsigned int seed, int depth,
              int found, int missed, int fa, int score, int pct, int usedPack = 0) {
    ShiftSettings st = makePreset(2);
    st.seed = seed;
    st.maxDepth = depth;
    st.incidentCount = found + missed;
    ShiftResult r;
    r.found = found; r.correctReason = found; r.missed = missed; r.falseAlarms = fa;
    r.score = score; r.percent = pct; r.avgDelaySec = 4.0;
    ResultRecord rec = makeResultRecord(login, time, st, ctx.scenarios.count(), r);
    rec.usedPack = usedPack;
    return ctx.results.add(rec);
}

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setFont(Theme::baseFont());
    app.setStyleSheet(Theme::styleSheet());
    QString dir = "test_gui_data_dir";
    QDir(dir).removeRecursively();
    QDir().mkpath(dir);

    AppContext ctx(dir.toStdString());
    ctx.prepareFiles();
    ctx.auth.registerUser("admin", "secret123", ROLE_ADMIN);
    ctx.auth.registerUser("ivanov", "pass1234", ROLE_ANALYST);
    ctx.currentUser = ctx.auth.login("admin", "secret123");
    MainWindow w(&ctx);
    w.show();
    QStackedWidget* st = w.findChild<QStackedWidget*>();

    cout << "Параметры смены: пакета ещё нет" << endl;
    w.showPage(PAGE_SETTINGS);
    QCheckBox* packBox = nullptr;
    foreach (QCheckBox* c, w.page(PAGE_SETTINGS)->findChildren<QCheckBox*>())
        if (c->text() == "Брать сценарии из пакета смены") packBox = c;
    check(packBox != nullptr && !packBox->isEnabled(), "без пакета переключатель «из пакета смены» отключён");

    cout << "Библиотека: просмотр, поиск, фильтры, сортировка" << endl;
    w.showPage(PAGE_LIBRARY);
    Page* lib = w.page(PAGE_LIBRARY);
    QTableWidget* table = lib->findChild<QTableWidget*>();
    QLineEdit* searchEdit = lib->findChild<QLineEdit*>("searchEdit");
    QComboBox* typeFilter = lib->findChild<QComboBox*>("typeFilter");
    QComboBox* depthFilter = lib->findChild<QComboBox*>("depthFilter");
    QComboBox* sortCombo = lib->findChild<QComboBox*>("sortCombo");
    QComboBox* sourceCombo = lib->findChild<QComboBox*>("sourceCombo");
    QLineEdit* idEdit = lib->findChild<QLineEdit*>("idEdit");
    check(table->rowCount() == 18 && allText(lib).contains("Показано 18 из 18"), "в таблице 18 сценариев");

    searchEdit->setText("ПАРОЛ");
    check(table->rowCount() == 2 && idAt(table, 0) == 1 && idAt(table, 1) == 3,
          "поиск «ПАРОЛ» без учёта регистра находит сценарии 1 и 3");
    searchEdit->setText("");
    typeFilter->setCurrentIndex(TYPE_SQL_INJECTION);
    check(table->rowCount() == 3, "фильтр по типу «SQL-инъекция»: 3 сценария");
    depthFilter->setCurrentIndex(2);
    check(table->rowCount() == 1 && idAt(table, 0) == 8, "плюс глубина 2: только сценарий 8");
    typeFilter->setCurrentIndex(0);
    depthFilter->setCurrentIndex(0);

    sortCombo->setCurrentIndex(1);   
    check(idAt(table, 0) == 7 && idAt(table, 17) == 4, "сортировка по названию: первый 7, последний 4");
    button(lib, "По возрастанию")->click();
    check(idAt(table, 0) == 4 && button(lib, "По убыванию") != nullptr, "порядок «по убыванию»: первый 4");
    button(lib, "По убыванию")->click();
    sortCombo->setCurrentIndex(0);

    cout << "Библиотека: поиск по номеру" << endl;
    idEdit->setText("5");
    button(lib, "Найти по номеру")->click();
    check(table->currentRow() >= 0 && idAt(table, table->currentRow()) == 5, "поиск по номеру 5: строка выбрана");
    idEdit->setText("99");
    button(lib, "Найти по номеру")->click();
    check(allText(lib).contains("нет"), "несуществующий номер: сообщение");
    typeFilter->setCurrentIndex(TYPE_SQL_INJECTION);
    idEdit->setText("5");
    button(lib, "Найти по номеру")->click();
    check(allText(lib).contains("скрыт"), "номер есть, но скрыт условием: сообщение");
    typeFilter->setCurrentIndex(0);

    cout << "Библиотека: добавление" << endl;
    QString dialogError;
    withModal(150, [&dialogError](QWidget* m) {   
        foreach (QPushButton* b, m->findChildren<QPushButton*>()) if (b->text() == "Сохранить") b->click();
        foreach (QLabel* l, m->findChildren<QLabel*>()) dialogError += l->text();
    });
    withModal(450, [](QWidget* m) {                  
        m->findChild<QLineEdit*>("nameEdit")->setText("Тестовый сценарий");
        m->findChild<QComboBox*>("typeCombo")->setCurrentIndex(2);
        m->findChild<QSpinBox*>("linesSpin")->setValue(7);
        m->findChild<QPlainTextEdit*>("explanationEdit")->setPlainText("Проверочный текст");
        foreach (QPushButton* b, m->findChildren<QPushButton*>()) if (b->text() == "Сохранить") b->click();
    });
    button(lib, "Добавить")->click();
    check(dialogError.contains("Название"), "пустое название: диалог остаётся и показывает причину");
    check(ctx.scenarios.count() == 19, "после исправления сценарий добавлен (19 записей)");
    Scenario added = ctx.scenarios.get(18);
    check(added.id == 19 && string(added.name) == "Тестовый сценарий" && added.type == 3 && added.lineCount == 7,
          "в файле верные значения нового сценария");
    check(table->currentRow() >= 0 && idAt(table, table->currentRow()) == 19, "новый сценарий выделен в таблице");

    cout << "Библиотека: изменение" << endl;
    QString prefilled;
    withModal(150, [&prefilled](QWidget* m) {
        prefilled = m->findChild<QLineEdit*>("nameEdit")->text();
        m->findChild<QComboBox*>("depthCombo")->setCurrentIndex(2);
        foreach (QPushButton* b, m->findChildren<QPushButton*>()) if (b->text() == "Сохранить") b->click();
    });
    button(lib, "Изменить")->click();
    check(prefilled == "Тестовый сценарий", "диалог открылся с данными выбранного сценария");
    Scenario edited = ctx.scenarios.get(ctx.scenarios.findIndexById(19));
    check(edited.id == 19 && edited.depth == 3 && ctx.scenarios.count() == 19, "глубина изменена, номер и число записей прежние");

    cout << "Библиотека: удаление" << endl;
    autoClick("Нет");
    button(lib, "Удалить")->click();
    check(ctx.scenarios.count() == 19, "ответ «Нет»: сценарий остался");
    autoClick("Да");
    button(lib, "Удалить")->click();
    check(ctx.scenarios.count() == 18 && ctx.scenarios.findIndexById(19) == -1, "ответ «Да»: сценарий удалён");

    cout << "Библиотека: пакет смены (второй файл)" << endl;
    typeFilter->setCurrentIndex(TYPE_SQL_INJECTION);
    button(lib, "Сформировать пакет смены")->click();
    check(ctx.pack.exists() && ctx.pack.count() == 3, "в пакет записаны 3 сценария SQL-инъекций");
    typeFilter->setCurrentIndex(0);
    sourceCombo->setCurrentIndex(1);
    check(table->rowCount() == 3 && !button(lib, "Добавить")->isEnabled() && !button(lib, "Удалить")->isEnabled(),
          "режим пакета: 3 строки, редактирование отключено");
    sourceCombo->setCurrentIndex(0);

    depthFilter->setCurrentIndex(1); 
    autoClick("Нет");
    button(lib, "Сформировать пакет смены")->click();
    check(ctx.pack.count() == 3, "замена пакета: ответ «Нет» оставляет прежний");
    autoClick("Да");
    button(lib, "Сформировать пакет смены")->click();
    check(ctx.pack.count() == 6, "ответ «Да»: пакет заменён (6 сценариев глубины 1)");
    depthFilter->setCurrentIndex(0);

    cout << "Параметры смены: сценарии из пакета" << endl;
    w.showPage(PAGE_SETTINGS);
    check(packBox->isEnabled(), "пакет создан: переключатель доступен");
    packBox->setChecked(true);
    button(w.page(PAGE_SETTINGS), "Начать смену")->click();
    check(current(w, st) == PAGE_GAME && ctx.shift.usedPack, "смена запущена по пакету");
    set<int> packIds;
    for (int i = 0; i < ctx.pack.count(); i++) packIds.insert(ctx.pack.get(i).id);
    bool onlyPack = true;
    foreach (const Incident& inc, ctx.shift.session.getJournal().incidents)
        if (packIds.count(inc.scenarioId) == 0) onlyPack = false;
    check(onlyPack, "все инциденты смены взяты из пакета");

    cout << "Результаты: таблица, фильтры, сортировка, рекорды" << endl;
    addRecord(ctx, "admin",  1000, 111, 3, 8, 2, 1, 500, 80); 
    addRecord(ctx, "ivanov", 2000, 222, 1, 3, 7, 3, 120, 30);  
    addRecord(ctx, "ivanov", 3000, 333, 2, 6, 4, 0, 300, 60); 
    addRecord(ctx, "petrova", 1500, 444, 3, 9, 1, 2, 700, 90); 
    w.showPage(PAGE_PROTOCOL);
    Page* prot = w.page(PAGE_PROTOCOL);
    QTableWidget* rt = prot->findChild<QTableWidget*>();
    QLineEdit* loginEdit = prot->findChild<QLineEdit*>("loginEdit");
    QComboBox* pDepth = prot->findChild<QComboBox*>("depthFilter");
    QSpinBox* percentSpin = prot->findChild<QSpinBox*>("percentSpin");
    QComboBox* pSort = prot->findChild<QComboBox*>("sortCombo");
    QComboBox* modeCombo = prot->findChild<QComboBox*>("modeCombo");
    check(rt->rowCount() == 4 && idAt(rt, 0) == 3 && idAt(rt, 1) == 2 && idAt(rt, 2) == 4, "4 результата, сначала самые новые: 3, 2, 4, 1");

    loginEdit->setText("ivanov");
    check(rt->rowCount() == 2, "фильтр по игроку ivanov: 2 записи");
    loginEdit->setText("");
    pDepth->setCurrentIndex(3);
    check(rt->rowCount() == 2, "глубина 3: 2 записи");
    pDepth->setCurrentIndex(0);
    percentSpin->setValue(70);
    check(rt->rowCount() == 2 && idAt(rt, 0) + idAt(rt, 1) == 5, "не меньше 70 процентов: записи 1 и 4");
    percentSpin->setValue(0);

    pSort->setCurrentIndex(1);   
    check(idAt(rt, 0) == 4 && idAt(rt, 1) == 1 && idAt(rt, 3) == 2, "сортировка по очкам: 4, 1, 3, 2");
    button(prot, "По убыванию")->click();
    check(idAt(rt, 0) == 2, "по возрастанию очков первым идёт 2");

    modeCombo->setCurrentIndex(1);
    check(rt->rowCount() == 4 && idAt(rt, 0) == 4 && !pSort->isEnabled(), "рекорды: по очкам, ручная сортировка отключена");
    modeCombo->setCurrentIndex(0);

    cout << "Результаты: повтор смены" << endl;
    pSort->setCurrentIndex(0);
    rt->setCurrentCell(0, 0);
    for (int row = 0; row < rt->rowCount(); row++) if (idAt(rt, row) == 4) rt->setCurrentCell(row, 0);
    check(allText(prot).contains("444"), "в подробностях виден seed выбранной смены");
    button(prot, "Повторить смену")->click();
    check(current(w, st) == PAGE_GAME && ctx.shift.settings.seed == 444u && !ctx.shift.training,
          "повтор: открыта игра с seed 444");
    ShiftSettings again = settingsFromRecord(ctx.results.get(ctx.results.findIndexById(4)));
    Journal expected = generateJournal(loadScenarios(ctx.scenarios, ScenarioFilter()), again);
    check(describeJournal(ctx.shift.session.getJournal()) == describeJournal(expected), "повторённый журнал совпадает с расчётным");

    ctx.scenarios.add(makeScenario("Лишний сценарий", 1, 1, 3, 2, "-"));
    w.showPage(PAGE_PROTOCOL);
    for (int row = 0; row < rt->rowCount(); row++) if (idAt(rt, row) == 4) rt->setCurrentCell(row, 0);
    autoClick("Нет");
    button(prot, "Повторить смену")->click();
    check(current(w, st) == PAGE_PROTOCOL, "библиотека изменилась: ответ «Нет» оставляет на таблице");
    autoClick("Да");
    button(prot, "Повторить смену")->click();
    check(current(w, st) == PAGE_GAME, "ответ «Да»: смена начата");
    ctx.scenarios.removeById(ctx.scenarios.get(ctx.scenarios.count() - 1).id);

    int packRecord = addRecord(ctx, "admin", 4000, 555, 1, 5, 5, 0, 200, 40, 1);  
    std::remove(ctx.pack.getPath().c_str());
    w.showPage(PAGE_PROTOCOL);
    for (int row = 0; row < rt->rowCount(); row++) if (idAt(rt, row) == packRecord) rt->setCurrentCell(row, 0);
    autoClick("Закрыть");
    button(prot, "Повторить смену")->click();
    check(current(w, st) == PAGE_PROTOCOL, "смена по пакету без пакета: повторить нельзя, сообщение");

    cout << "Результаты: удаление" << endl;
    int before = ctx.results.count();
    for (int row = 0; row < rt->rowCount(); row++) if (idAt(rt, row) == 2) rt->setCurrentCell(row, 0);
    autoClick("Нет");
    button(prot, "Удалить результат")->click();
    check(ctx.results.count() == before, "удаление: ответ «Нет»");
    autoClick("Да");
    button(prot, "Удалить результат")->click();
    check(ctx.results.count() == before - 1 && ctx.results.findIndexById(2) == -1, "удаление: ответ «Да», записи 2 больше нет");

    cout << "Права аналитика" << endl;
    ctx.currentUser = ctx.auth.login("ivanov", "pass1234");
    w.showPage(PAGE_LIBRARY);
    check(current(w, st) == PAGE_MENU, "аналитика библиотека не пускает: открыто меню");
    w.showPage(PAGE_PROTOCOL);
    check(loginEdit->isHidden() && button(prot, "Удалить результат")->isHidden(), "у аналитика нет отбора по игроку и кнопки удаления");
    check(rt->rowCount() == 1 && string(ctx.results.get(ctx.results.findIndexById(idAt(rt, 0))).login) == "ivanov",
          "аналитик видит только свои смены");
    modeCombo->setCurrentIndex(1);
    check(rt->rowCount() == ctx.results.count(), "в рекордах аналитик видит всех игроков");

    cout << endl << "Итог: пройдено " << passed << ", провалено " << failed << endl;
    return failed == 0 ? 0 : 1;
}