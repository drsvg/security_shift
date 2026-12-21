#ifndef QUERY_H
#define QUERY_H

#include <string>
#include <vector>
#include "scenario_file.h"
using namespace std;

const int SORT_BY_ID = 1;
const int SORT_BY_NAME = 2;
const int SORT_BY_TYPE = 3;
const int SORT_BY_DEPTH = 4;
const int SORT_BY_LINES = 5;

struct ScenarioFilter {
    int type;        
    int minDepth;    
    int maxDepth;    
    string text;     
    ScenarioFilter() : type(0), minDepth(1), maxDepth(MAX_DEPTH), text("") {}
};

string sortFieldName(int field);

void validateFilter(const ScenarioFilter& filter);

bool matchesFilter(const Scenario& s, const ScenarioFilter& filter);

int findNextIndex(const ScenarioFile& file, const ScenarioFilter& filter, int start);

bool findScenarioById(const ScenarioFile& file, int id, Scenario& result);

vector<Scenario> loadScenarios(const ScenarioFile& file, const ScenarioFilter& filter);

void sortScenarios(vector<Scenario>& list, int field, bool ascending);

int buildSelection(const ScenarioFile& source, const string& targetPath,
                   const ScenarioFilter& filter);

#endif
