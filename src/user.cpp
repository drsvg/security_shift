#include "user.h"
#include "app_error.h"
#include <cstring>
#include <cctype>
using namespace std;

string roleName(int role) {
    if (role == ROLE_ADMIN) {
        return "Администратор";
    }
    if (role == ROLE_ANALYST) {
        return "Аналитик";
    }
    return "Неизвестная роль";
}

string normalizeLogin(const string& login) {
    string result = login;
    for (size_t i = 0; i < result.size(); i++) {
        result[i] = static_cast<char>(tolower(static_cast<unsigned char>(result[i])));
    }
    return result;
}

void validateLogin(const string& login) {
    const string rule = "Логин: от 3 до 20 символов, только латинские буквы, цифры и знак «_»";
    if (login.size() < 3 || login.size() > 20) {
        throw ValidationError(rule);
    }
    for (size_t i = 0; i < login.size(); i++) {
        char c = login[i];
        bool good = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_';
        if (!good) {
            throw ValidationError(rule);
        }
    }
}

void validatePassword(const string& password) {
    if (password.size() < 6 || password.size() > 64) {
        throw ValidationError("Пароль: от 6 до 64 символов");
    }
}

void validateUser(const User& u) {
    if (u.id <= 0) {
        throw ValidationError("Учётная запись: неверный номер");
    }
    if (memchr(u.login, '\0', LOGIN_SIZE) == NULL) {
        throw ValidationError("Учётная запись: повреждено поле логина");
    }
    validateLogin(string(u.login));
    if (memchr(u.salt, '\0', SALT_SIZE) == NULL || strlen(u.salt) != 16) {
        throw ValidationError("Учётная запись: повреждено поле соли");
    }
    if (memchr(u.hash, '\0', HASH_SIZE) == NULL || strlen(u.hash) != 64) {
        throw ValidationError("Учётная запись: повреждено поле хеша");
    }
    if (u.role != ROLE_ADMIN && u.role != ROLE_ANALYST) {
        throw ValidationError("Учётная запись: неизвестная роль");
    }
}
