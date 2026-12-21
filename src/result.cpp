#include "result.h"
#include "app_error.h"
#include <cstring>
#include <ctime>
using namespace std;

long long currentTimestamp() {
    return static_cast<long long>(time(NULL));
}

string formatTimestamp(long long timestamp) {
    time_t t = static_cast<time_t>(timestamp);
    struct tm* parts = localtime(&t);
    if (parts == NULL) {
        return "--.--.---- --:--";
    }
    char buffer[32];
    strftime(buffer, sizeof(buffer), "%d.%m.%Y %H:%M", parts);
    return string(buffer);
}

ResultRecord makeResultRecord(const string& login, long long timestamp,
                              const ShiftSettings& settings, int scenarioCount,
                              const ShiftResult& result) {
    ResultRecord r;
    memset(&r, 0, sizeof(r));
    setText(r.login, LOGIN_SIZE, login, "Логин");
    r.timestamp = timestamp;

    r.seed = settings.seed;
    r.durationSec = settings.durationSec;
    r.speed = settings.speed;
    r.maxDepth = settings.maxDepth;
    r.incidentCount = settings.incidentCount;
    r.falseAlarmPercent = settings.falseAlarmPercent;
    r.scenarioCount = scenarioCount;

    r.found = result.found;
    r.correctReason = result.correctReason;
    r.missed = result.missed;
    r.falseAlarms = result.falseAlarms;
    r.score = result.score;
    r.percent = result.percent;
    r.avgDelayTenths = static_cast<int>(result.avgDelaySec * 10 + 0.5);
    return r;
}

ShiftSettings settingsFromRecord(const ResultRecord& record) {
    ShiftSettings s;
    s.seed = record.seed;
    s.durationSec = record.durationSec;
    s.speed = record.speed;
    s.maxDepth = record.maxDepth;
    s.incidentCount = record.incidentCount;
    s.falseAlarmPercent = record.falseAlarmPercent;
    return s;
}

void validateResult(const ResultRecord& r) {
    if (r.id <= 0) {
        throw ValidationError("Результат: неверный номер записи");
    }
    if (memchr(r.login, '\0', LOGIN_SIZE) == NULL || strlen(r.login) == 0) {
        throw ValidationError("Результат: повреждено поле логина");
    }
    if (r.timestamp <= 0) {
        throw ValidationError("Результат: неверная дата");
    }
    validateSettings(settingsFromRecord(r));

    if (r.scenarioCount < 0) {
        throw ValidationError("Результат: неверное число сценариев");
    }
    if (r.usedPack != 0 && r.usedPack != 1) {
        throw ValidationError("Результат: неверный источник сценариев");
    }
    if (r.found < 0 || r.missed < 0 || r.falseAlarms < 0 || r.correctReason < 0 ||
        r.correctReason > r.found || r.found + r.missed != r.incidentCount) {
        throw ValidationError("Результат: числа найденных и пропущенных инцидентов не сходятся");
    }
    if (r.percent < 0 || r.percent > 100 || r.avgDelayTenths < 0) {
        throw ValidationError("Результат: неверный процент или время реакции");
    }
}
