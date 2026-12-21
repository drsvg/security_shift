#ifndef USER_H
#define USER_H

#include <string>
using namespace std;

const int LOGIN_SIZE = 24;
const int SALT_SIZE = 17;   
const int HASH_SIZE = 65;  

const int ROLE_ADMIN = 1;     
const int ROLE_ANALYST = 2;  

struct User {
    int id;
    char login[LOGIN_SIZE];
    char salt[SALT_SIZE];
    char hash[HASH_SIZE];
    int role;
};

string roleName(int role);

string normalizeLogin(const string& login);

void validateLogin(const string& login);   
void validatePassword(const string& password);
void validateUser(const User& u);

#endif
