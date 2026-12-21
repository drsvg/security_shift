#include <iostream>
#include "shift_session.h"
#include "default_scenarios.h"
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

int main() {
    ShiftSettings s = makePreset(2);
    s.seed = 4242;
    Journal journal = generateJournal(defaultScenarios(), s);
    ShiftSession session;

    cout << "Начало смены" << endl;
    check(!session.isStarted(), "до начала смена не запущена");
    session.reset(journal);
    check(session.isStarted() && !session.isFinished(), "смена запущена");
    check(session.visibleLineCount() == 0 && session.elapsedSec() == 0, "в начале нет ни строк, ни времени");
    check(session.remainingSec() == s.durationSec, "осталось полное время смены");

    cout << "Появление строк" << endl;
    session.advance(10000);
    int expected = 0;
    for (size_t i = 0; i < journal.lines.size(); i++) {
        if (journal.lines[i].timeSec <= 10) {
            expected++;
        }
    }
    check(session.visibleLineCount() == expected && expected > 0, "за 10 секунд появились нужные строки");
    check(session.elapsedSec() == 10 && session.remainingSec() == s.durationSec - 10, "время и остаток верные");
    int before = session.visibleLineCount();
    session.advance(0);
    session.advance(-5);
    check(session.visibleLineCount() == before && session.elapsedMs_() == 10000, "нулевой и отрицательный шаг ничего не меняют");

    cout << "Отметки" << endl;
    bool caught = false;
    try { session.addMark(session.visibleLineCount() + 1, 1); } catch (const ValidationError& e) { caught = true; }
    check(caught, "строку, которой ещё нет, отметить нельзя");

    caught = false;
    try { session.addMark(1, 9); } catch (const ValidationError& e) { caught = true; }
    check(caught, "неизвестная причина отклонена");

    session.addMark(1, TYPE_PORT_SCAN);
    check(session.isMarked(1) && session.markedType(1) == TYPE_PORT_SCAN, "строка 1 отмечена выбранной причиной");
    check(!session.isMarked(2) && session.markedType(2) == 0, "строка 2 не отмечена");
    check(session.getMarks().size() == 1 && session.getMarks()[0].timeSec == 10, "в отметке записано время 10 с");

    caught = false;
    try { session.addMark(1, TYPE_BRUTE_FORCE); } catch (const ValidationError& e) { caught = true; }
    check(caught && session.markedType(1) == TYPE_PORT_SCAN, "повторная отметка той же строки отклонена");

    cout << "Конец смены" << endl;
    session.advance(1000 * 1000);
    check(session.isFinished(), "время вышло: смена завершена");
    check(session.elapsedSec() == s.durationSec && session.remainingSec() == 0, "время остановилось на длительности смены");
    check(session.visibleLineCount() == static_cast<int>(journal.lines.size()), "все строки появились");
    caught = false;
    try { session.addMark(2, 1); } catch (const ValidationError& e) { caught = true; }
    check(caught, "после конца смены отметки не принимаются");
    int frozen = session.elapsedMs_();
    session.advance(5000);
    check(session.elapsedMs_() == frozen, "после конца смены время не идёт");

    ShiftResult r = session.finish();
    ShiftResult direct = evaluateShift(journal, session.getMarks());
    check(r.score == direct.score && r.falseAlarms == direct.falseAlarms, "итоги совпадают с прямым подсчётом");

    cout << "Досрочное завершение и новая смена" << endl;
    session.reset(journal);
    session.advance(30000);
    session.addMark(1, TYPE_PORT_SCAN);
    ShiftResult early = session.finish();
    check(session.isFinished() && early.incidentsTotal == s.incidentCount, "досрочное завершение: все инциденты в подсчёте");
    check(early.missed + early.found == early.incidentsTotal, "найденные и пропущенные дают общее число");
    session.reset(journal);
    check(!session.isFinished() && session.getMarks().empty() && session.visibleLineCount() == 0,
          "после reset состояние чистое");

    cout << endl << "Итог: пройдено " << passed << ", провалено " << failed << endl;
    return failed == 0 ? 0 : 1;
}