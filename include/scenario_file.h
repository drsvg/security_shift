#ifndef SCENARIO_FILE_H
#define SCENARIO_FILE_H

#include "record_file.h"
#include "scenario.h"
using namespace std;

class ScenarioFile : public RecordFile {
public:
    ScenarioFile(const string& filePath);

    Scenario get(int index) const;          
    int add(Scenario s);                     
    void addCopy(const Scenario& s);         
    void update(int index, const Scenario& s);
    void removeById(int id);                
    int findIndexById(int id) const;      
};

#endif
