#ifndef DEFAULT_SCENARIOS_H
#define DEFAULT_SCENARIOS_H

#include <vector>
#include "scenario_file.h"
using namespace std;

vector<Scenario> defaultScenarios();

int fillDefaultScenarios(ScenarioFile& file);

#endif
