#include "scenario.h"
#include "app_error.h"
#include <cstring>
using namespace std;

string incidentTypeName(int type) {
    switch (type) {
        case TYPE_BRUTE_FORCE:   return "Подбор пароля";
        case TYPE_PORT_SCAN:     return "Сканирование портов";
        case TYPE_SQL_INJECTION: return "SQL-инъекция";
        case TYPE_PRIVILEGE:     return "Повышение привилегий";
        case TYPE_DATA_LEAK:     return "Утечка данных";
        case TYPE_OFF_HOURS:     return "Активность в нерабочее время";
        default:                 return "Неизвестный тип";
    }
}

void setText(char* dest, int size, const string& src, const string& fieldName) {
    if (static_cast<int>(src.size()) >= size) {
        throw ValidationError("Поле «" + fieldName + "» слишком длинное: максимум "
                              + to_string(size - 1) + " байт (русская буква занимает 2 байта)");
    }
    memset(dest, 0, size);
    memcpy(dest, src.c_str(), src.size());
}

static bool isTerminated(const char* text, int size) {
    return memchr(text, '\0', size) != NULL;
}

void validateScenario(const Scenario& s) {
    if (s.id <= 0) {
        throw ValidationError("Поле «Номер»: должно быть больше нуля");
    }
    if (!isTerminated(s.name, NAME_SIZE) || strlen(s.name) == 0) {
        throw ValidationError("Поле «Название»: не должно быть пустым");
    }
    if (s.type < 1 || s.type > TYPE_COUNT) {
        throw ValidationError("Поле «Тип»: допустимы значения от 1 до " + to_string(TYPE_COUNT));
    }
    if (s.depth < 1 || s.depth > MAX_DEPTH) {
        throw ValidationError("Поле «Глубина»: допустимы значения от 1 до " + to_string(MAX_DEPTH));
    }
    if (s.lineCount < 1 || s.lineCount > MAX_LINE_COUNT) {
        throw ValidationError("Поле «Число строк»: допустимы значения от 1 до "
                              + to_string(MAX_LINE_COUNT));
    }
    if (s.intervalSec < 1 || s.intervalSec > MAX_INTERVAL) {
        throw ValidationError("Поле «Интервал»: допустимы значения от 1 до "
                              + to_string(MAX_INTERVAL) + " секунд");
    }
    if (!isTerminated(s.explanation, EXPLANATION_SIZE)) {
        throw ValidationError("Поле «Пояснение»: повреждено");
    }
}

Scenario makeScenario(const string& name, int type, int depth,
                      int lineCount, int intervalSec, const string& explanation) {
    Scenario s;
    memset(&s, 0, sizeof(s));
    s.id = 0;
    setText(s.name, NAME_SIZE, name, "Название");
    s.type = type;
    s.depth = depth;
    s.lineCount = lineCount;
    s.intervalSec = intervalSec;
    setText(s.explanation, EXPLANATION_SIZE, explanation, "Пояснение");
    return s;
}
