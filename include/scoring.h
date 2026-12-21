#ifndef SCORING_H
#define SCORING_H

#include <map>
#include <string>
#include <vector>
#include "journal.h"
using namespace std;

const int SCORE_FULL = 100;        
const int SCORE_MIN = 20;          
const int SCORE_LOSS_PER_SEC = 1;    
const int PENALTY_FALSE_ALARM = 20;  
const int PENALTY_MISSED = 50;      

struct Mark {
    int lineNumber;
    int chosenType;    
    int timeSec;       
};

struct IncidentReport {
    int incidentNumber;
    bool found;
    bool correctReason;
    int chosenType;     
    int delaySec;      
    int points;      
};

struct TypeStat {
    int total;
    int correct;
};

struct ShiftResult {
    int incidentsTotal;
    int found;            
    int correctReason;  
    int missed;
    int falseAlarms;
    int score;
    int maxScore;
    int percent;      
    int precision;   
    int recall;         
    double avgDelaySec; 
    int bestType;         
    int worstType;       
    string rank;
    vector<IncidentReport> reports;
    vector<int> falseLines;       
    map<int, TypeStat> byType;

    ShiftResult();
};

int pointsForReaction(int delaySec);

string rankName(int percent);
int rankLevel(int percent);   

ShiftResult evaluateShift(const Journal& journal, const vector<Mark>& marks);

#endif
