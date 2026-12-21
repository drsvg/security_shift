#ifndef JOURNAL_H
#define JOURNAL_H

#include <string>
#include <vector>
#include "scenario.h"
using namespace std;

const int SHIFT_START_SEC = 10 * 3600;

struct ShiftSettings {
    unsigned int seed;     
    int durationSec;    
    int speed;             
    int maxDepth;     
    int incidentCount;    
    int falseAlarmPercent; 

    ShiftSettings();   
};

ShiftSettings makePreset(int level);
string presetName(int level);

void validateSettings(const ShiftSettings& settings);

// Одна строка журнала
struct LogLine {
    int number;            
    int timeSec;        
    string ip;
    string user;
    string message;
    int incidentNumber;   
    bool benign;    
    int seq;           
};

struct Incident {
    int number;                 
    int scenarioId;
    string name;    
    int type;
    int depth;
    vector<int> lineNumbers;    
    int visibleLine;      
    int visibleTimeSec;        
    string explanation;    
};

struct Journal {
    ShiftSettings settings;
    vector<LogLine> lines;
    vector<Incident> incidents;
};

Journal generateJournal(const vector<Scenario>& scenarios, const ShiftSettings& settings);

string formatLineTime(int timeSec);

string describeJournal(const Journal& journal);

#endif
