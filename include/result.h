#ifndef RESULT_H
#define RESULT_H

#include <string>
#include "journal.h"
#include "scoring.h"
#include "user.h"
using namespace std;

struct ResultRecord {
    int id;
    char login[LOGIN_SIZE];    
    long long timestamp;        
	
    unsigned int seed;
    int durationSec;
    int speed;
    int maxDepth;
    int incidentCount;
    int falseAlarmPercent;
    int scenarioCount;          
    int usedPack;              
	
    int found;
    int correctReason;
    int missed;
    int falseAlarms;
    int score;
    int percent;
    int avgDelayTenths;         
};

long long currentTimestamp();

string formatTimestamp(long long timestamp);

ResultRecord makeResultRecord(const string& login, long long timestamp,
                              const ShiftSettings& settings, int scenarioCount,
                              const ShiftResult& result);

ShiftSettings settingsFromRecord(const ResultRecord& record);

void validateResult(const ResultRecord& record);

#endif
