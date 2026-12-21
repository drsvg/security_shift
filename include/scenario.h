#ifndef SCENARIO_H
#define SCENARIO_H

#include <string>
using namespace std;

const int NAME_SIZE = 96;
const int EXPLANATION_SIZE = 300;

const int TYPE_BRUTE_FORCE = 1;  
const int TYPE_PORT_SCAN = 2;     
const int TYPE_SQL_INJECTION = 3; 
const int TYPE_PRIVILEGE = 4;     
const int TYPE_DATA_LEAK = 5;     
const int TYPE_OFF_HOURS = 6;     
const int TYPE_COUNT = 6;

const int MAX_DEPTH = 3;
const int MAX_LINE_COUNT = 50;
const int MAX_INTERVAL = 60;

struct Scenario {
    int id;                  
    char name[NAME_SIZE];          
    int type;                   
    int depth;                      
    int lineCount;    
    int intervalSec;        
    char explanation[EXPLANATION_SIZE]; 
};

string incidentTypeName(int type);

void setText(char* dest, int size, const string& src, const string& fieldName);

void validateScenario(const Scenario& s);

Scenario makeScenario(const string& name, int type, int depth,
                      int lineCount, int intervalSec, const string& explanation);

#endif
