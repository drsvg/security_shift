#ifndef RESULT_FILE_H
#define RESULT_FILE_H

#include "record_file.h"
#include "result.h"
using namespace std;

class ResultFile : public RecordFile {
public:
    ResultFile(const string& filePath);

    ResultRecord get(int index) const;
    int add(ResultRecord record);          
    int findIndexById(int id) const;      
    void removeById(int id);
};

#endif
