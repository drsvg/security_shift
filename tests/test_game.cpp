#include <iostream>
#include "journal.h"
#include "scoring.h"
#include "rng.h"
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

vector<Scenario> sampleLibrary() {
    vector<Scenario> list;
    list.push_back(makeScenario("Подбор пароля к SSH", TYPE_BRUTE_FORCE, 2, 15, 2, "Много неудачных входов"));
    list.push_back(makeScenario("Сканирование портов сервера", TYPE_PORT_SCAN, 2, 20, 1, "Перебор портов"));
    list.push_back(makeScenario("Инъекция в форму входа", TYPE_SQL_INJECTION, 1, 1, 1, "Фрагмент SQL в запросе"));
    list.push_back(makeScenario("Повышение прав через sudo", TYPE_PRIVILEGE, 3, 6, 4, "Рост прав"));
    list.push_back(makeScenario("Выгрузка базы клиентов", TYPE_DATA_LEAK, 3, 8, 3, "Большая выгрузка"));
    list.push_back(makeScenario("Вход ночью с нового адреса", TYPE_OFF_HOURS, 3, 4, 5, "Ночной вход"));
    list.push_back(makeScenario("Быстрый перебор паролей", TYPE_BRUTE_FORCE, 1, 10, 1, "Быстрый перебор"));
    list.push_back(makeScenario("Медленное сканирование", TYPE_PORT_SCAN, 3, 12, 6, "Медленный перебор"));
    for (size_t i = 0; i < list.size(); i++) {
        list[i].id = static_cast<int>(i) + 1;
    }
    return list;
}

Journal manualJournal() {
    Journal j;
    for (int i = 1; i <= 12; i++) {
        LogLine line;
        line.number = i;
        line.timeSec = i * 5;
        line.ip = "192.168.0.1";
        line.user = "ivanov";
        line.message = "Событие";
        line.incidentNumber = 0;
        line.benign = (i == 8);
        line.seq = i;
        j.lines.push_back(line);
    }
    int owners[13] = {0, 0, 1, 1, 1, 0, 2, 2, 0, 0, 3, 0, 0};
    for (int i = 1; i <= 12; i++) {
        j.lines[i - 1].incidentNumber = owners[i];
    }

    Incident a;
    a.number = 1; a.scenarioId = 1; a.name = "А"; a.type = 1; a.depth = 1;
    a.lineNumbers.push_back(2); a.lineNumbers.push_back(3); a.lineNumbers.push_back(4);
    a.visibleLine = 3; a.visibleTimeSec = 15; a.explanation = "";
    Incident b;
    b.number = 2; b.scenarioId = 2; b.name = "Б"; b.type = 2; b.depth = 1;
    b.lineNumbers.push_back(6); b.lineNumbers.push_back(7);
    b.visibleLine = 6; b.visibleTimeSec = 30; b.explanation = "";
    Incident c;
    c.number = 3; c.scenarioId = 3; c.name = "В"; c.type = 3; c.depth = 1;
    c.lineNumbers.push_back(10);
    c.visibleLine = 10; c.visibleTimeSec = 50; c.explanation = "";
    j.incidents.push_back(a);
    j.incidents.push_back(b);
    j.incidents.push_back(c);
    return j;
}

Mark makeMark(int line, int type, int time) {
    Mark m;
    m.lineNumber = line;
    m.chosenType = type;
    m.timeSec = time;
    return m;
}

int main() {
    cout << "Генератор случайных чисел" << endl;
    Random r1(777);
    Random r2(777);
    bool same = true;
    for (int i = 0; i < 20; i++) {
        if (r1.next(1, 1000) != r2.next(1, 1000)) {
            same = false;
        }
    }
    check(same, "один seed даёт одну и ту же последовательность");
    Random r3(5);
    check(r3.next(3, 3) == 3, "диапазон из одного числа");
    unsigned int seed = makeRandomSeed();
    check(seed >= 1 && seed <= 999999999u, "случайный seed в допустимых границах");

    cout << "Время строки" << endl;
    check(formatLineTime(0) == "10:00:00", "начало смены: 10:00:00");
    check(formatLineTime(3725) == "11:02:05", "через 3725 секунд: 11:02:05");

    cout << "Проверка параметров" << endl;
    vector<Scenario> library = sampleLibrary();
    ShiftSettings bad = makePreset(2);
    bad.seed = 0;
    bool caught = false;
    try { generateJournal(library, bad); } catch (const ValidationError& e) { caught = true; }
    check(caught, "seed = 0 отклонён");

    bad = makePreset(2);
    bad.seed = 1;
    bad.speed = 9;
    caught = false;
    try { generateJournal(library, bad); } catch (const ValidationError& e) { caught = true; }
    check(caught, "скорость 9 отклонена");

    bad = makePreset(2);
    bad.seed = 1;
    bad.incidentCount = 0;
    caught = false;
    try { generateJournal(library, bad); } catch (const ValidationError& e) { caught = true; }
    check(caught, "ноль инцидентов отклонён");

    cout << "Генерация журнала" << endl;
    ShiftSettings s = makePreset(2);
    s.seed = 12345;
    Journal j1 = generateJournal(library, s);
    Journal j2 = generateJournal(library, s);
    check(describeJournal(j1) == describeJournal(j2), "одинаковый seed даёт одинаковый журнал");

    ShiftSettings other = s;
    other.seed = 54321;
    Journal j3 = generateJournal(library, other);
    check(describeJournal(j1) != describeJournal(j3), "другой seed даёт другой журнал");

    check(static_cast<int>(j1.incidents.size()) == s.incidentCount, "число инцидентов как в параметрах");

    bool orderOk = true;
    bool timeOk = true;
    for (size_t i = 0; i < j1.lines.size(); i++) {
        if (j1.lines[i].number != static_cast<int>(i) + 1) {
            orderOk = false;
        }
        if (i > 0 && j1.lines[i].timeSec < j1.lines[i - 1].timeSec) {
            timeOk = false;
        }
        if (j1.lines[i].timeSec < 0 || j1.lines[i].timeSec > s.durationSec) {
            timeOk = false;
        }
    }
    check(orderOk, "строки пронумерованы подряд с 1");
    check(timeOk, "время строк не убывает и не выходит за длительность смены");

    bool incidentsOk = true;
    bool sameSource = true;
    for (size_t i = 0; i < j1.incidents.size(); i++) {
        const Incident& inc = j1.incidents[i];
        int expected = 0;
        for (size_t k = 0; k < library.size(); k++) {
            if (library[k].id == inc.scenarioId) {
                expected = library[k].lineCount;
            }
        }
        if (static_cast<int>(inc.lineNumbers.size()) != expected) {
            incidentsOk = false;
        }
        bool visibleInside = false;
        for (size_t k = 0; k < inc.lineNumbers.size(); k++) {
            const LogLine& line = j1.lines[inc.lineNumbers[k] - 1];
            if (line.incidentNumber != inc.number) {
                incidentsOk = false;
            }
            if (inc.lineNumbers[k] == inc.visibleLine) {
                visibleInside = true;
            }
            if (line.ip != j1.lines[inc.lineNumbers[0] - 1].ip ||
                line.user != j1.lines[inc.lineNumbers[0] - 1].user) {
                sameSource = false;
            }
        }
        if (!visibleInside || inc.visibleTimeSec != j1.lines[inc.visibleLine - 1].timeSec) {
            incidentsOk = false;
        }
    }
    check(incidentsOk, "у каждого инцидента верное число строк и корректная «заметная» строка");
    check(sameSource, "все строки инцидента идут с одного адреса и от одной учётной записи");

    cout << "Влияние параметров" << endl;
    ShiftSettings easy = s;
    easy.maxDepth = 1;
    Journal jd = generateJournal(library, easy);
    bool depthOk = true;
    for (size_t i = 0; i < jd.incidents.size(); i++) {
        if (jd.incidents[i].depth != 1) {
            depthOk = false;
        }
    }
    check(depthOk, "при глубине 1 все инциденты имеют глубину 1");

    ShiftSettings slow = s;
    slow.speed = 1;
    ShiftSettings fast = s;
    fast.speed = 5;
    check(generateJournal(library, fast).lines.size() > generateJournal(library, slow).lines.size(),
          "при большей скорости строк в журнале больше");

    ShiftSettings noTraps = s;
    noTraps.falseAlarmPercent = 0;
    Journal jn = generateJournal(library, noTraps);
    int benignCount = 0;
    for (size_t i = 0; i < jn.lines.size(); i++) {
        if (jn.lines[i].benign) {
            benignCount++;
        }
    }
    check(benignCount == 0, "при 0 процентов безобидных странностей их нет");

    ShiftSettings manyTraps = fast;
    manyTraps.falseAlarmPercent = 50;
    Journal jm = generateJournal(library, manyTraps);
    benignCount = 0;
    for (size_t i = 0; i < jm.lines.size(); i++) {
        if (jm.lines[i].benign) {
            benignCount++;
        }
    }
    check(benignCount > 0, "при 50 процентах безобидные странности появляются");

    vector<Scenario> deepOnly;
    deepOnly.push_back(library[3]);
    ShiftSettings shallow = s;
    shallow.maxDepth = 1;
    caught = false;
    try {
        generateJournal(deepOnly, shallow);
    } catch (const ValidationError& e) {
        caught = true;
        cout << "      сообщение: " << e.what() << endl;
    }
    check(caught, "нет подходящих сценариев: понятная ошибка");

    cout << "Очки за скорость реакции" << endl;
    check(pointsForReaction(0) == 100, "без промедления: 100");
    check(pointsForReaction(10) == 80, "через 10 секунд: 80");
    check(pointsForReaction(100) == 20, "очень поздно: не меньше 20");

    cout << "Подсчёт итогов смены (журнал собран вручную)" << endl;
    Journal manual = manualJournal();

    vector<Mark> marks;
    marks.push_back(makeMark(4, 1, 20));  
    marks.push_back(makeMark(6, 4, 30));  
    marks.push_back(makeMark(5, 2, 25));   
    marks.push_back(makeMark(5, 2, 26)); 
    marks.push_back(makeMark(3, 1, 40));  
    ShiftResult r = evaluateShift(manual, marks);
    check(r.found == 2 && r.correctReason == 1, "найдено 2, из них верная причина у 1");
    check(r.missed == 1, "пропущен 1 инцидент");
    check(r.falseAlarms == 1, "одна ложная тревога (повторная отметка не в счёт)");
    check(r.score == 70, "очки: 90 + 50 - 50 - 20 = 70");
    check(r.maxScore == 300 && r.percent == 23, "максимум 300, набрано 23 процента");
    check(r.rank == "Стажёр", "звание «Стажёр»");
    check(r.precision == 66 && r.recall == 66, "точность и полнота по 66 процентов");
    check(r.avgDelaySec > 2.49 && r.avgDelaySec < 2.51, "среднее время реакции 2,5 с");
    check(r.bestType == 1 && r.worstType == 2, "лучший тип 1, худший тип 2");
    check(r.reports[0].points == 90 && r.reports[1].points == 50 && r.reports[2].points == -50,
          "разбор: очки по инцидентам 90, 50, -50");
    check(r.falseLines.size() == 1 && r.falseLines[0] == 5, "в списке ложных тревог строка 5");

    marks.clear();
    marks.push_back(makeMark(2, 1, 10)); 
    marks.push_back(makeMark(6, 2, 30));
    marks.push_back(makeMark(10, 3, 50));
    r = evaluateShift(manual, marks);
    check(r.score == 300 && r.percent == 100 && r.rank == "Эксперт", "всё найдено сразу: 300, «Эксперт»");
    check(r.worstType == 0 && r.precision == 100 && r.recall == 100, "худшего типа нет, точность и полнота 100");

    marks.clear();
    marks.push_back(makeMark(10, 3, 110));
    r = evaluateShift(manual, marks);
    check(r.reports[2].points == 20, "найден с большим опозданием: минимум 20 очков");

    r = evaluateShift(manual, vector<Mark>());
    check(r.score == -150 && r.percent == 0 && r.missed == 3, "без отметок: минус 150, 0 процентов");
    check(r.precision == 0 && r.recall == 0 && r.bestType == 0, "без отметок: точность и полнота 0");

    cout << "Ошибки в отметках" << endl;
    marks.clear();
    marks.push_back(makeMark(99, 1, 10));
    caught = false;
    try { evaluateShift(manual, marks); } catch (const ValidationError& e) { caught = true; }
    check(caught, "несуществующая строка отклонена");

    marks.clear();
    marks.push_back(makeMark(2, 9, 10));
    caught = false;
    try { evaluateShift(manual, marks); } catch (const ValidationError& e) { caught = true; }
    check(caught, "неизвестная причина отклонена");

    cout << "Идеальный игрок на сгенерированном журнале" << endl;
    marks.clear();
    for (size_t i = 0; i < j1.incidents.size(); i++) {
        marks.push_back(makeMark(j1.incidents[i].visibleLine, j1.incidents[i].type,
                                 j1.incidents[i].visibleTimeSec));
    }
    r = evaluateShift(j1, marks);
    check(r.score == 100 * s.incidentCount && r.falseAlarms == 0 && r.missed == 0,
          "при верных отметках в нужный момент очки максимальные");

    cout << endl << "Итог: пройдено " << passed << ", провалено " << failed << endl;
    return failed == 0 ? 0 : 1;
}