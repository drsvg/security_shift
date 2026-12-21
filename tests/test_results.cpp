#include <iostream>
#include <fstream>
#include <cstdio>
#include "default_scenarios.h"
#include "result_file.h"
#include "result_query.h"
#include "app_error.h"
using namespace std;

int passed = 0;
int failed = 0;

void check(bool condition, const string& text) {
    if (condition) {
        passed++;
        cout << "  [пройден] " << text << endl;
    } else {
        failed++;
        cout << "  [ПРОВАЛ]  " << text << endl;
    }
}

string idsOf(const vector<ResultRecord>& list) {
    string result;
    for (size_t i = 0; i < list.size(); i++) {
        if (i > 0) {
            result += ",";
        }
        result += to_string(list[i].id);
    }
    return result;
}

ShiftResult fakeResult(int found, int correct, int missed, int falseAlarms, int score, int percent) {
    ShiftResult r;
    r.found = found;
    r.correctReason = correct;
    r.missed = missed;
    r.falseAlarms = falseAlarms;
    r.score = score;
    r.percent = percent;
    r.avgDelaySec = 3.4;
    return r;
}

ResultRecord makeFake(const string& login, long long time, int score, int percent,
                      int depth, int found, int missed) {
    ShiftSettings s = makePreset(2);
    s.seed = 1000 + static_cast<unsigned int>(time);
    s.maxDepth = depth;
    s.incidentCount = found + missed;
    return makeResultRecord(login, time, s, 18, fakeResult(found, found, missed, 0, score, percent));
}

int main() {
    const string scenariosPath = "test_r_scenarios.bin";
    const string resultsPath = "test_r_results.bin";
    remove(scenariosPath.c_str());
    remove(resultsPath.c_str());

    cout << "Готовый набор сценариев" << endl;
    vector<Scenario> defaults = defaultScenarios();
    check(defaults.size() == 18, "в наборе 18 сценариев");

    int perType[TYPE_COUNT + 1] = {0};
    int perDepth[MAX_DEPTH + 1] = {0};
    for (size_t i = 0; i < defaults.size(); i++) {
        perType[defaults[i].type]++;
        perDepth[defaults[i].depth]++;
    }
    bool evenTypes = true;
    for (int t = 1; t <= TYPE_COUNT; t++) {
        if (perType[t] != 3) {
            evenTypes = false;
        }
    }
    check(evenTypes, "каждого типа по 3 сценария");
    check(perDepth[1] == 6 && perDepth[2] == 6 && perDepth[3] == 6, "каждой глубины по 6 сценариев");

    ScenarioFile library(scenariosPath);
    library.createIfMissing();
    check(fillDefaultScenarios(library) == 18 && library.count() == 18, "пустая библиотека заполнена");
    bool caught = false;
    try {
        fillDefaultScenarios(library);
    } catch (const ValidationError& e) {
        caught = true;
        cout << "      сообщение: " << e.what() << endl;
    }
    check(caught && library.count() == 18, "непустую библиотеку набор не трогает");

    cout << "Готовые сценарии с генератором" << endl;
    bool allWork = true;
    bool perfect = true;
    for (int level = 1; level <= 3; level++) {
        for (unsigned int seed = 1; seed <= 20; seed++) {
            ShiftSettings s = makePreset(level);
            s.seed = seed;
            try {
                Journal j = generateJournal(defaults, s);
                vector<Mark> marks;
                for (size_t i = 0; i < j.incidents.size(); i++) {
                    Mark m;
                    m.lineNumber = j.incidents[i].visibleLine;
                    m.chosenType = j.incidents[i].type;
                    m.timeSec = j.incidents[i].visibleTimeSec;
                    marks.push_back(m);
                }
                if (evaluateShift(j, marks).score != 100 * s.incidentCount) {
                    perfect = false;
                }
            } catch (const AppError& e) {
                allWork = false;
            }
        }
    }
    check(allWork, "все три уровня сложности работают на 20 разных seed");
    check(perfect, "идеальная игра везде даёт максимум очков");

    cout << "Протокол результатов" << endl;
    ResultFile results(resultsPath);
    results.createIfMissing();

    ShiftSettings played = makePreset(2);
    played.seed = 282736272;
    Journal journal = generateJournal(defaults, played);
    vector<Mark> marks;
    Mark first;
    first.lineNumber = journal.incidents[0].visibleLine;
    first.chosenType = journal.incidents[0].type;
    first.timeSec = journal.incidents[0].visibleTimeSec + 4;
    marks.push_back(first);
    ShiftResult shiftResult = evaluateShift(journal, marks);

    ResultRecord record = makeResultRecord("ivanov", 1700000000, played, library.count(), shiftResult);
    int id = results.add(record);
    check(id == 1 && results.count() == 1, "результат сохранён, номер 1");

    ResultFile reopened(resultsPath);
    ResultRecord back = reopened.get(0);
    check(string(back.login) == "ivanov" && back.seed == 282736272u && back.score == shiftResult.score,
          "после перезапуска данные на месте (игрок, seed, очки)");
    check(back.avgDelayTenths == 40, "среднее время реакции 4,0 с хранится как 40");

    caught = false;
    try {
        results.add(record);
    } catch (const ValidationError& e) {
        caught = true;
        cout << "      сообщение: " << e.what() << endl;
    }
    check(caught && results.count() == 1, "повторное сохранение той же смены отклонено");

    cout << "Повтор смены по записи" << endl;
    ShiftSettings again = settingsFromRecord(back);
    Journal repeated = generateJournal(defaults, again);
    check(describeJournal(repeated) == describeJournal(journal), "повтор по seed даёт тот же журнал");
    check(back.scenarioCount == 18, "в записи сохранено число сценариев библиотеки");
    check(back.usedPack == 0, "по умолчанию сценарии берутся из библиотеки (usedPack = 0)");

    ResultRecord fromPack = makeFake("ivanov", 5000, 100, 50, 2, 5, 3);
    fromPack.usedPack = 1;
    int packId = results.add(fromPack);
    check(results.get(results.findIndexById(packId)).usedPack == 1, "признак «из пакета» сохраняется в файле");
    results.removeById(packId);
    ResultRecord wrongSource = makeFake("ivanov", 5100, 100, 50, 2, 5, 3);
    wrongSource.usedPack = 2;
    caught = false;
    try { results.add(wrongSource); } catch (const ValidationError& e) { caught = true; }
    check(caught, "неверный источник сценариев отклонён");

    cout << "Проверка записей" << endl;
    ResultRecord broken = makeFake("ivanov", 1700000100, 100, 150, 2, 5, 3);
    caught = false;
    try { results.add(broken); } catch (const ValidationError& e) { caught = true; }
    check(caught, "процент больше 100 отклонён");

    broken = makeFake("ivanov", 1700000200, 100, 50, 2, 5, 3);
    broken.missed = 7;
    caught = false;
    try { results.add(broken); } catch (const ValidationError& e) { caught = true; }
    check(caught, "найдено и пропущено не сходится с числом инцидентов: отклонено");
    check(results.count() == 1, "неверные записи в файл не попали");

    cout << "Фильтрация и сортировка" << endl;
    remove(resultsPath.c_str());
    ResultFile table(resultsPath);
    table.createIfMissing();
    table.add(makeFake("admin",   1000, 500, 80, 3, 8, 2));   
    table.add(makeFake("ivanov",  2000, 120, 30, 1, 3, 7));  
    table.add(makeFake("ivanov",  3000, 300, 60, 2, 6, 4));   
    table.add(makeFake("petrova", 1500, 700, 90, 3, 9, 1));  

    ResultFilter f;
    check(idsOf(loadResults(table, f)) == "1,2,3,4", "пустое условие: все записи");
    f.login = "Ivanov";
    check(idsOf(loadResults(table, f)) == "2,3", "игрок ivanov (регистр не важен): 2, 3");
    f = ResultFilter();
    f.maxDepth = 3;
    check(idsOf(loadResults(table, f)) == "1,4", "глубина 3: 1, 4");
    f = ResultFilter();
    f.minPercent = 60;
    check(idsOf(loadResults(table, f)) == "1,3,4", "не меньше 60 процентов: 1, 3, 4");
    f.login = "ivanov";
    check(idsOf(loadResults(table, f)) == "3", "ivanov и не меньше 60 процентов: 3");

    int streamed = 0;
    f = ResultFilter();
    int index = findNextResultIndex(table, f, 0);
    while (index != -1) {
        streamed++;
        index = findNextResultIndex(table, f, index + 1);
    }
    check(streamed == 4, "поиск без массива обходит все 4 записи");

    vector<ResultRecord> list = loadResults(table, ResultFilter());
    sortResults(list, SORT_RES_SCORE, false);
    check(idsOf(list) == "4,1,3,2", "рекорды: по очкам, от большего к меньшему");
    sortResults(list, SORT_RES_DATE, true);
    check(idsOf(list) == "1,4,2,3", "по дате, от старых к новым");
    sortResults(list, SORT_RES_LOGIN, true);
    check(idsOf(list) == "1,2,3,4", "по игроку");
    sortResults(list, SORT_RES_PERCENT, true);
    check(idsOf(list) == "2,3,1,4", "по проценту");
    sortResults(list, SORT_RES_FOUND, false);
    check(idsOf(list) == "4,1,3,2", "по числу найденных, по убыванию");

    f = ResultFilter();
    f.minPercent = 150;
    caught = false;
    try { loadResults(table, f); } catch (const ValidationError& e) { caught = true; }
    check(caught, "неверное условие отклонено");

    cout << "Удаление" << endl;
    table.removeById(2);
    check(table.count() == 3 && table.findIndexById(2) == -1, "запись 2 удалена");
    check(table.get(0).id == 1 && table.get(1).id == 3 && table.get(2).id == 4, "остальные записи на месте");
    caught = false;
    try { table.removeById(99); } catch (const ValidationError& e) { caught = true; }
    check(caught, "удаление несуществующей записи даёт ошибку");
    ifstream temp((resultsPath + ".tmp").c_str());
    check(!temp.good(), "временный файл не остался");

    cout << "Дата" << endl;
    string date = formatTimestamp(1700000000);
    check(date.size() == 16 && date[2] == '.' && date[5] == '.' && date[10] == ' ' && date[13] == ':',
          "формат даты «ДД.ММ.ГГГГ ЧЧ:ММ»");

    remove(scenariosPath.c_str());
    remove(resultsPath.c_str());
    cout << endl << "Итог: пройдено " << passed << ", провалено " << failed << endl;
    return failed == 0 ? 0 : 1;
}