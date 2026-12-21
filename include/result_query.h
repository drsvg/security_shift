#ifndef RESULT_QUERY_H
#define RESULT_QUERY_H

#include <string>
#include <vector>
#include "result_file.h"
using namespace std;

const int SORT_RES_DATE = 1;
const int SORT_RES_SCORE = 2;
const int SORT_RES_PERCENT = 3;
const int SORT_RES_LOGIN = 4;
const int SORT_RES_FOUND = 5;

struct ResultFilter {
    string login;      
    int maxDepth;    
    int minPercent;    

    ResultFilter() : login(""), maxDepth(0), minPercent(0) {}
};

string resultSortName(int field);

void validateResultFilter(const ResultFilter& filter);
bool matchesResultFilter(const ResultRecord& r, const ResultFilter& filter);

int findNextResultIndex(const ResultFile& file, const ResultFilter& filter, int start);

vector<ResultRecord> loadResults(const ResultFile& file, const ResultFilter& filter);

void sortResults(vector<ResultRecord>& list, int field, bool ascending);

#endif
