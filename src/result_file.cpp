#include "result_file.h"
#include "app_error.h"
#include <cstring>
using namespace std;

ResultFile::ResultFile(const string& filePath)
    : RecordFile(filePath, sizeof(ResultRecord), "RESULTS") {
}

ResultRecord ResultFile::get(int index) const {
    ResultRecord r;
    readRecord(index, &r);
    return r;
}

int ResultFile::add(ResultRecord record) {
    record.id = nextId();
    validateResult(record);

    int total = count();
    for (int i = 0; i < total; i++) {
        ResultRecord old = get(i);
        if (strcmp(old.login, record.login) == 0 && old.seed == record.seed &&
            old.timestamp == record.timestamp) {
            throw ValidationError("Результаты этой смены уже сохранены");
        }
    }

    appendRecord(&record);
    return record.id;
}

int ResultFile::findIndexById(int id) const {
    int total = count();
    for (int i = 0; i < total; i++) {
        if (get(i).id == id) {
            return i;
        }
    }
    return -1;
}

void ResultFile::removeById(int id) {
    int index = findIndexById(id);
    if (index == -1) {
        throw ValidationError("Результат с номером " + to_string(id) + " не найден");
    }
    removeRecord(index);
}
