#include "scenario_file.h"
#include "app_error.h"
using namespace std;

ScenarioFile::ScenarioFile(const string& filePath)
    : RecordFile(filePath, sizeof(Scenario), "SCENARIO") {
}

Scenario ScenarioFile::get(int index) const {
    Scenario s;
    readRecord(index, &s);
    return s;
}

int ScenarioFile::add(Scenario s) {
    s.id = nextId();
    validateScenario(s);
    appendRecord(&s);
    return s.id;
}

void ScenarioFile::addCopy(const Scenario& s) {
    validateScenario(s);
    appendRecord(&s);
}

void ScenarioFile::update(int index, const Scenario& s) {
    Scenario old = get(index);
    if (old.id != s.id) {
        throw ValidationError("Нельзя менять номер записи");
    }
    validateScenario(s);
    writeRecord(index, &s);
}

int ScenarioFile::findIndexById(int id) const {
    int total = count();
    for (int i = 0; i < total; i++) {
        Scenario s = get(i);
        if (s.id == id) {
            return i;
        }
    }
    return -1;
}

void ScenarioFile::removeById(int id) {
    int index = findIndexById(id);
    if (index == -1) {
        throw ValidationError("Сценарий с номером " + to_string(id) + " не найден");
    }
    removeRecord(index);
}
