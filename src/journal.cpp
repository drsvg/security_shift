#include "journal.h"
#include "log_text.h"
#include "rng.h"
#include "app_error.h"
#include <algorithm>
using namespace std;

ShiftSettings::ShiftSettings()
    : seed(0), durationSec(300), speed(3), maxDepth(2), incidentCount(8), falseAlarmPercent(15) {
}

ShiftSettings makePreset(int level) {
    ShiftSettings s;
    if (level == 1) {
        s.durationSec = 180; s.speed = 1; s.maxDepth = 1; s.incidentCount = 4; s.falseAlarmPercent = 5;
    } else if (level == 3) {
        s.durationSec = 480; s.speed = 5; s.maxDepth = 3; s.incidentCount = 12; s.falseAlarmPercent = 25;
    }
    return s;
}

string presetName(int level) {
    if (level == 1) {
        return "Лёгкий";
    }
    if (level == 3) {
        return "Трудный";
    }
    return "Обычный";
}

void validateSettings(const ShiftSettings& s) {
    if (s.seed < 1 || s.seed > 999999999u) {
        throw ValidationError("Seed: допустимы значения от 1 до 999999999");
    }
    if (s.durationSec < 60 || s.durationSec > 1800) {
        throw ValidationError("Длительность смены: от 60 до 1800 секунд");
    }
    if (s.speed < 1 || s.speed > 5) {
        throw ValidationError("Скорость журнала: от 1 до 5");
    }
    if (s.maxDepth < 1 || s.maxDepth > MAX_DEPTH) {
        throw ValidationError("Глубина инцидентов: от 1 до " + to_string(MAX_DEPTH));
    }
    if (s.incidentCount < 1 || s.incidentCount > 20) {
        throw ValidationError("Число инцидентов: от 1 до 20");
    }
    if (s.falseAlarmPercent < 0 || s.falseAlarmPercent > 50) {
        throw ValidationError("Доля безобидных странностей: от 0 до 50 процентов");
    }
}

struct Plan {
    int scenarioIndex;
    int start;
};

static bool lessPlan(const Plan& a, const Plan& b) {
    if (a.start != b.start) {
        return a.start < b.start;
    }
    return a.scenarioIndex < b.scenarioIndex;
}

static bool lessLine(const LogLine& a, const LogLine& b) {
    if (a.timeSec != b.timeSec) {
        return a.timeSec < b.timeSec;
    }
    return a.seq < b.seq;
}

static bool isExternalType(int type) {
    return type == TYPE_BRUTE_FORCE || type == TYPE_PORT_SCAN || type == TYPE_SQL_INJECTION;
}

Journal generateJournal(const vector<Scenario>& scenarios, const ShiftSettings& settings) {
    validateSettings(settings);

    Journal journal;
    journal.settings = settings;
    Random rng(settings.seed);

    vector<Scenario> usable;
    for (size_t i = 0; i < scenarios.size(); i++) {
        const Scenario& s = scenarios[i];
        int span = (s.lineCount - 1) * s.intervalSec;
        if (s.depth <= settings.maxDepth && span <= settings.durationSec - 15) {
            usable.push_back(s);
        }
    }
    if (usable.empty()) {
        throw ValidationError("В библиотеке нет сценариев, подходящих под параметры смены");
    }

    vector<Plan> plans;
    for (int i = 0; i < settings.incidentCount; i++) {
        Plan p;
        p.scenarioIndex = rng.next(0, static_cast<int>(usable.size()) - 1);
        const Scenario& s = usable[p.scenarioIndex];
        int span = (s.lineCount - 1) * s.intervalSec;
        p.start = rng.next(5, settings.durationSec - span - 5);
        plans.push_back(p);
    }
    sort(plans.begin(), plans.end(), lessPlan);   
	
    vector<LogLine> raw;
    int seq = 0;
    for (size_t i = 0; i < plans.size(); i++) {
        const Scenario& s = usable[plans[i].scenarioIndex];

        Incident incident;
        incident.number = static_cast<int>(i) + 1;
        incident.scenarioId = s.id;
        incident.name = s.name;
        incident.type = s.type;
        incident.depth = s.depth;
        incident.visibleLine = 0;
        incident.visibleTimeSec = 0;
        incident.explanation = s.explanation;
        journal.incidents.push_back(incident);

        string ip = isExternalType(s.type) ? makeExternalIp(rng) : makeInternalIp(rng);
        string user = (s.type == TYPE_PRIVILEGE) ? string("guest") : makeUserName(rng);

        for (int k = 0; k < s.lineCount; k++) {
            LogLine line;
            line.number = 0;
            line.timeSec = plans[i].start + k * s.intervalSec;
            line.ip = ip;
            line.user = user;
            line.message = incidentMessage(s.type, s.depth, k, s.lineCount, rng);
            line.incidentNumber = incident.number;
            line.benign = false;
            line.seq = seq++;
            raw.push_back(line);
        }
    }

    int baseGap = 7 - settings.speed;
    int t = rng.next(1, 2 * baseGap - 1);
    while (t < settings.durationSec) {
        LogLine line;
        line.number = 0;
        line.timeSec = t;
        line.ip = makeInternalIp(rng);
        line.user = makeUserName(rng);
        line.incidentNumber = 0;
        bool benign = rng.next(1, 100) <= settings.falseAlarmPercent;
        line.benign = benign;
        line.message = benign ? benignMessage(rng) : normalMessage(rng);
        line.seq = seq++;
        raw.push_back(line);

        t += rng.next(1, 2 * baseGap - 1);
    }

    stable_sort(raw.begin(), raw.end(), lessLine);
    for (size_t i = 0; i < raw.size(); i++) {
        raw[i].number = static_cast<int>(i) + 1;
        if (raw[i].incidentNumber > 0) {
            journal.incidents[raw[i].incidentNumber - 1].lineNumbers.push_back(raw[i].number);
        }
    }
    journal.lines = raw;

    for (size_t i = 0; i < journal.incidents.size(); i++) {
        Incident& inc = journal.incidents[i];
        int n = static_cast<int>(inc.lineNumbers.size());
        inc.visibleLine = inc.lineNumbers[(n + 1) / 2 - 1];
        inc.visibleTimeSec = journal.lines[inc.visibleLine - 1].timeSec;
    }

    return journal;
}

string formatLineTime(int timeSec) {
    int total = SHIFT_START_SEC + timeSec;
    int hours = (total / 3600) % 24;
    int minutes = (total / 60) % 60;
    int seconds = total % 60;

    string result;
    result += (hours < 10 ? "0" : "") + to_string(hours) + ":";
    result += (minutes < 10 ? "0" : "") + to_string(minutes) + ":";
    result += (seconds < 10 ? "0" : "") + to_string(seconds);
    return result;
}

string describeJournal(const Journal& journal) {
    string text;
    for (size_t i = 0; i < journal.lines.size(); i++) {
        const LogLine& line = journal.lines[i];
        text += to_string(line.number) + " " + formatLineTime(line.timeSec) + " "
              + line.ip + " " + line.user + " " + line.message;
        if (line.incidentNumber > 0) {
            text += " [инцидент " + to_string(line.incidentNumber) + "]";
        }
        if (line.benign) {
            text += " [безобидная]";
        }
        text += "\n";
    }
    return text;
}
