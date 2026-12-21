#include "auth.h"
#include "sha256.h"
#include "app_error.h"
#include <random>
#include <cstring>
using namespace std;

const int HASH_ROUNDS = 1000;

string hashPassword(const string& salt, const string& password) {
    string h = sha256(salt + password);
    for (int i = 1; i < HASH_ROUNDS; i++) {
        h = sha256(h + salt);
    }
    return h;
}

static string makeSalt() {
    random_device generator;
    const char* digits = "0123456789abcdef";
    string salt;
    for (int i = 0; i < 16; i++) {
        salt += digits[generator() % 16];
    }
    return salt;
}

Auth::Auth(UserFile& file) : users(file) {
}

bool Auth::hasUsers() const {
    return users.count() > 0;
}

void Auth::registerUser(const string& login, const string& password, int role) {
    string name = normalizeLogin(login);
    validateLogin(name);
    validatePassword(password);

    if (users.findIndexByLogin(name) != -1) {
        throw ValidationError("Пользователь с таким логином уже существует");
    }

    User u;
    memset(&u, 0, sizeof(u));
    string salt = makeSalt();
    string hash = hashPassword(salt, password);
    strcpy(u.login, name.c_str());
    strcpy(u.salt, salt.c_str());
    strcpy(u.hash, hash.c_str());
    u.role = role;

    users.add(u);
}

User Auth::login(const string& login, const string& password) const {
    string name = normalizeLogin(login);
    int index = users.findIndexByLogin(name);

    if (index == -1) {
        hashPassword("0000000000000000", password);
        throw AuthError("Неверный логин или пароль");
    }

    User u = users.get(index);
    if (hashPassword(string(u.salt), password) != string(u.hash)) {
        throw AuthError("Неверный логин или пароль");
    }
    return u;
}
