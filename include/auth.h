#ifndef AUTH_H
#define AUTH_H

#include <string>
#include "user_file.h"
using namespace std;

string hashPassword(const string& salt, const string& password);

class Auth {
private:
    UserFile& users;

public:
    Auth(UserFile& file);

    bool hasUsers() const;  
    void registerUser(const string& login, const string& password, int role);
    User login(const string& login, const string& password) const;
};

#endif
