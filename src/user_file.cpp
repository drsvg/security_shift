#include "user_file.h"
#include "app_error.h"
#include <cstring>
using namespace std;

UserFile::UserFile(const string& filePath)
    : RecordFile(filePath, sizeof(User), "USERS") {
}

User UserFile::get(int index) const {
    User u;
    readRecord(index, &u);
    return u;
}

int UserFile::add(User u) {
    u.id = nextId();
    validateUser(u);
    appendRecord(&u);
    return u.id;
}

int UserFile::findIndexByLogin(const string& login) const {
    int total = count();
    for (int i = 0; i < total; i++) {
        User u = get(i);
        if (string(u.login) == login) {
            return i;
        }
    }
    return -1;
}
