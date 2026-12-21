#include "query.h"
#include "text_utils.h"
#include "app_error.h"
#include <algorithm>
#include <cstdio>
using namespace std;

string sortFieldName(int field) {
    switch (field) {
        case SORT_BY_ID:    return "номер";
        case SORT_BY_NAME:  return "название";
        case SORT_BY_TYPE:  return "тип";
        case SORT_BY_DEPTH: return "глубина";
        case SORT_BY_LINES: return "число строк";
        default:            return "неизвестное поле";
    }
}

void validateFilter(const ScenarioFilter& filter) {
    if (filter.type < 0 || filter.type > TYPE_COUNT) {
        throw ValidationError("Тип в условии: допустимы значения от 0 до "
                              + to_string(TYPE_COUNT) + " (0 - любой)");
    }
    if (filter.minDepth < 1 || filter.maxDepth > MAX_DEPTH || filter.minDepth > filter.maxDepth) {
        throw ValidationError("Глубина в условии: границы от 1 до " + to_string(MAX_DEPTH)
                              + ", «от» не больше «до»");
    }
}

bool matchesFilter(const Scenario& s, const ScenarioFilter& filter) {
    if (filter.type != 0 && s.type != filter.type) {
        return false;
    }
    if (s.depth < filter.minDepth || s.depth > filter.maxDepth) {
        return false;
    }
    if (!filter.text.empty()) {
        string name = toLowerRu(string(s.name));
        if (name.find(toLowerRu(filter.text)) == string::npos) {
            return false;
        }
    }
    return true;
}

int findNextIndex(const ScenarioFile& file, const ScenarioFilter& filter, int start) {
    validateFilter(filter);
    int total = file.count();
    for (int i = start; i < total; i++) {
        Scenario s = file.get(i);
        if (matchesFilter(s, filter)) {
            return i;
        }
    }
    return -1;
}

bool findScenarioById(const ScenarioFile& file, int id, Scenario& result) {
    int index = file.findIndexById(id);
    if (index == -1) {
        return false;
    }
    result = file.get(index);
    return true;
}

vector<Scenario> loadScenarios(const ScenarioFile& file, const ScenarioFilter& filter) {
    vector<Scenario> list;
    int index = findNextIndex(file, filter, 0);
    while (index != -1) {
        list.push_back(file.get(index));
        index = findNextIndex(file, filter, index + 1);
    }
    return list;
}

static bool lessById(const Scenario& a, const Scenario& b) {
    return a.id < b.id;
}

static bool lessByName(const Scenario& a, const Scenario& b) {
    string nameA = toLowerRu(string(a.name));
    string nameB = toLowerRu(string(b.name));
    if (nameA != nameB) {
        return nameA < nameB;
    }
    return a.id < b.id;
}

static bool lessByType(const Scenario& a, const Scenario& b) {
    if (a.type != b.type) {
        return a.type < b.type;
    }
    return a.id < b.id;
}

static bool lessByDepth(const Scenario& a, const Scenario& b) {
    if (a.depth != b.depth) {
        return a.depth < b.depth;
    }
    return a.id < b.id;
}

static bool lessByLines(const Scenario& a, const Scenario& b) {
    if (a.lineCount != b.lineCount) {
        return a.lineCount < b.lineCount;
    }
    return a.id < b.id;
}

void sortScenarios(vector<Scenario>& list, int field, bool ascending) {
    switch (field) {
        case SORT_BY_ID:    sort(list.begin(), list.end(), lessById);    break;
        case SORT_BY_NAME:  sort(list.begin(), list.end(), lessByName);  break;
        case SORT_BY_TYPE:  sort(list.begin(), list.end(), lessByType);  break;
        case SORT_BY_DEPTH: sort(list.begin(), list.end(), lessByDepth); break;
        case SORT_BY_LINES: sort(list.begin(), list.end(), lessByLines); break;
        default:
            throw ValidationError("Неизвестное поле сортировки");
    }
    if (!ascending) {
        reverse(list.begin(), list.end());
    }
}

int buildSelection(const ScenarioFile& source, const string& targetPath,
                   const ScenarioFilter& filter) {
    validateFilter(filter);
    if (targetPath == source.getPath()) {
        throw ValidationError("Второй файл не может совпадать с исходным");
    }

    string tempPath = targetPath + ".tmp";
    remove(tempPath.c_str());  

    int copied = 0;
    try {
        ScenarioFile temp(tempPath);
        temp.createIfMissing();

        int index = findNextIndex(source, filter, 0);
        while (index != -1) {
            temp.addCopy(source.get(index));
            copied++;
            index = findNextIndex(source, filter, index + 1);
        }
    } catch (...) {
        remove(tempPath.c_str());
        throw;
    }

    if (rename(tempPath.c_str(), targetPath.c_str()) != 0) {
        remove(tempPath.c_str());
        throw FileError("Не удалось сохранить второй файл: " + targetPath);
    }
    return copied;
}
