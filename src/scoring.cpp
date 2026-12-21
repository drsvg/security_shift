#include "scoring.h"
#include "app_error.h"
using namespace std;

ShiftResult::ShiftResult()
    : incidentsTotal(0), found(0), correctReason(0), missed(0), falseAlarms(0),
      score(0), maxScore(0), percent(0), precision(0), recall(0), avgDelaySec(0),
      bestType(0), worstType(0), rank("") {
}

int pointsForReaction(int delaySec) {
    int points = SCORE_FULL - SCORE_LOSS_PER_SEC * delaySec;
    if (points < SCORE_MIN) {
        points = SCORE_MIN;
    }
    return points;
}

int rankLevel(int percent) {
    if (percent < 30) {
        return 1;
    }
    if (percent < 60) {
        return 2;
    }
    if (percent < 85) {
        return 3;
    }
    return 4;
}

string rankName(int percent) {
    if (percent < 30) {
        return "Стажёр";
    }
    if (percent < 60) {
        return "Аналитик";
    }
    if (percent < 85) {
        return "Старший аналитик";
    }
    return "Эксперт";
}

ShiftResult evaluateShift(const Journal& journal, const vector<Mark>& marks) {
    ShiftResult result;
    int incidentTotal = static_cast<int>(journal.incidents.size());
    int lineTotal = static_cast<int>(journal.lines.size());

    result.incidentsTotal = incidentTotal;
    result.maxScore = incidentTotal * SCORE_FULL;

    for (int i = 0; i < incidentTotal; i++) {
        IncidentReport report;
        report.incidentNumber = i + 1;
        report.found = false;
        report.correctReason = false;
        report.chosenType = 0;
        report.delaySec = 0;
        report.points = -PENALTY_MISSED;
        result.reports.push_back(report);

        TypeStat& stat = result.byType[journal.incidents[i].type];
        stat.total++;
    }

    vector<bool> lineMarked(lineTotal + 1, false);
    int delaySum = 0;

    for (size_t m = 0; m < marks.size(); m++) {
        const Mark& mark = marks[m];
        if (mark.lineNumber < 1 || mark.lineNumber > lineTotal) {
            throw ValidationError("Отметка относится к несуществующей строке журнала");
        }
        if (mark.chosenType < 1 || mark.chosenType > TYPE_COUNT) {
            throw ValidationError("В отметке указана неизвестная причина");
        }

        if (lineMarked[mark.lineNumber]) {
            continue;
        }
        lineMarked[mark.lineNumber] = true;

        const LogLine& line = journal.lines[mark.lineNumber - 1];
        if (line.incidentNumber == 0) {
            result.falseAlarms++;
            result.falseLines.push_back(mark.lineNumber);
            continue;
        }

        IncidentReport& report = result.reports[line.incidentNumber - 1];
        if (report.found) {
            continue;
        }
        const Incident& incident = journal.incidents[line.incidentNumber - 1];

        int delay = mark.timeSec - incident.visibleTimeSec;
        if (delay < 0) {
            delay = 0;   
        }
        int points = pointsForReaction(delay);

        report.found = true;
        report.chosenType = mark.chosenType;
        report.delaySec = delay;
        report.correctReason = (mark.chosenType == incident.type);
        if (!report.correctReason) {
            points = points / 2;   
        }
        report.points = points;

        result.found++;
        delaySum += delay;
        if (report.correctReason) {
            result.correctReason++;
            result.byType[incident.type].correct++;
        }
    }

    for (int i = 0; i < incidentTotal; i++) {
        result.score += result.reports[i].points;
        if (!result.reports[i].found) {
            result.missed++;
        }
    }
    result.score -= result.falseAlarms * PENALTY_FALSE_ALARM;

    if (result.maxScore > 0 && result.score > 0) {
        result.percent = result.score * 100 / result.maxScore;
        if (result.percent > 100) {
            result.percent = 100;
        }
    }
    int marked = result.found + result.falseAlarms;
    if (marked > 0) {
        result.precision = result.found * 100 / marked;
    }
    if (incidentTotal > 0) {
        result.recall = result.found * 100 / incidentTotal;
    }
    if (result.found > 0) {
        result.avgDelaySec = static_cast<double>(delaySum) / result.found;
    }
    result.rank = rankName(result.percent);

    int bestCorrect = 0, bestTotal = 1;
    int worstCorrect = 1, worstTotal = 1;
    bool worstSet = false;
    for (map<int, TypeStat>::const_iterator it = result.byType.begin();
         it != result.byType.end(); ++it) {
        int type = it->first;
        const TypeStat& stat = it->second;
        if (stat.correct > 0 && stat.correct * bestTotal > bestCorrect * stat.total) {
            result.bestType = type;
            bestCorrect = stat.correct;
            bestTotal = stat.total;
        }
        if (stat.correct < stat.total &&
            (!worstSet || stat.correct * worstTotal < worstCorrect * stat.total)) {
            result.worstType = type;
            worstCorrect = stat.correct;
            worstTotal = stat.total;
            worstSet = true;
        }
    }
    return result;
}
