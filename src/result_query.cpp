#include "result_query.h"
#include "app_error.h"
#include <algorithm>
#include <cstring>
using namespace std;

string resultSortName(int field) {
    switch (field) {
        case SORT_RES_DATE:    return "дата";
        case SORT_RES_SCORE:   return "очки";
        case SORT_RES_PERCENT: return "процент";
        case SORT_RES_LOGIN:   return "игрок";
        case SORT_RES_FOUND:   return "найдено";
        default:               return "неизвестное поле";
    }
}

void validateResultFilter(const ResultFilter& filter) {
    if (filter.maxDepth < 0 || filter.maxDepth > MAX_DEPTH) {
        throw ValidationError("Глубина в условии: от 0 до " + to_string(MAX_DEPTH) + " (0 - любая)");
    }
    if (filter.minPercent < 0 || filter.minPercent > 100) {
        throw ValidationError("Процент в условии: от 0 до 100");
    }
}

bool matchesResultFilter(const ResultRecord& r, const ResultFilter& filter) {
    if (!filter.login.empty() && string(r.login) != normalizeLogin(filter.login)) {
        return false;
    }
    if (filter.maxDepth != 0 && r.maxDepth != filter.maxDepth) {
        return false;
    }
    return r.percent >= filter.minPercent;
}

int findNextResultIndex(const ResultFile& file, const ResultFilter& filter, int start) {
    validateResultFilter(filter);
    int total = file.count();
    for (int i = start; i < total; i++) {
        if (matchesResultFilter(file.get(i), filter)) {
            return i;
        }
    }
    return -1;
}

vector<ResultRecord> loadResults(const ResultFile& file, const ResultFilter& filter) {
    vector<ResultRecord> list;
    int index = findNextResultIndex(file, filter, 0);
    while (index != -1) {
        list.push_back(file.get(index));
        index = findNextResultIndex(file, filter, index + 1);
    }
    return list;
}

static bool lessByDate(const ResultRecord& a, const ResultRecord& b) {
    if (a.timestamp != b.timestamp) {
        return a.timestamp < b.timestamp;
    }
    return a.id < b.id;
}

static bool lessByScore(const ResultRecord& a, const ResultRecord& b) {
    if (a.score != b.score) {
        return a.score < b.score;
    }
    return a.id < b.id;
}

static bool lessByPercent(const ResultRecord& a, const ResultRecord& b) {
    if (a.percent != b.percent) {
        return a.percent < b.percent;
    }
    return a.id < b.id;
}

static bool lessByLogin(const ResultRecord& a, const ResultRecord& b) {
    int cmp = strcmp(a.login, b.login);
    if (cmp != 0) {
        return cmp < 0;
    }
    return a.id < b.id;
}

static bool lessByFound(const ResultRecord& a, const ResultRecord& b) {
    if (a.found != b.found) {
        return a.found < b.found;
    }
    return a.id < b.id;
}

void sortResults(vector<ResultRecord>& list, int field, bool ascending) {
    switch (field) {
        case SORT_RES_DATE:    sort(list.begin(), list.end(), lessByDate);    break;
        case SORT_RES_SCORE:   sort(list.begin(), list.end(), lessByScore);   break;
        case SORT_RES_PERCENT: sort(list.begin(), list.end(), lessByPercent); break;
        case SORT_RES_LOGIN:   sort(list.begin(), list.end(), lessByLogin);   break;
        case SORT_RES_FOUND:   sort(list.begin(), list.end(), lessByFound);   break;
        default:
            throw ValidationError("Неизвестное поле сортировки");
    }
    if (!ascending) {
        reverse(list.begin(), list.end());
    }
}
