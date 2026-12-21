#ifndef APP_CONTEXT_H
#define APP_CONTEXT_H

#include <string>
#include "scenario_file.h"
#include "user_file.h"
#include "result_file.h"
#include "auth.h"
#include "shift_session.h"
using namespace std;

struct ShiftData {
    ShiftSettings settings;
    bool training;          
    int scenarioCount;  
    bool usedPack;      
    ShiftSession session;
    ShiftResult result;
    bool hasResult;
    bool saved;             
    long long endTimestamp; 

    ShiftData() : training(false), scenarioCount(0), usedPack(false), hasResult(false), saved(false), endTimestamp(0) {}
};

class AppContext {
public:
    ScenarioFile scenarios;  
    ScenarioFile pack;     
    UserFile users;
    ResultFile results;
    Auth auth;

    User currentUser;
    bool loggedIn;
    ShiftData shift;

    AppContext(const string& dataDir);

    void prepareFiles();

    void startShift(const ShiftSettings& settings, bool training, bool usePack = false);

    bool packReady() const;

    void finishShift();

    void saveShiftResult();
};

#endif
