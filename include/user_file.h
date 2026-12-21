#ifndef USER_FILE_H
#define USER_FILE_H

#include "record_file.h"
#include "user.h"
using namespace std;

class UserFile : public RecordFile {
public:
    UserFile(const string& filePath);

    User get(int index) const;
    int add(User u);                             
    int findIndexByLogin(const string& login) const; 
};

#endif
