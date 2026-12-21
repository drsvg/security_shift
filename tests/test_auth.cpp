#include <iostream>
#include <fstream>
#include <sstream>
#include <cstdio>
#include "sha256.h"
#include "auth.h"
#include "app_error.h"
using namespace std;

int passed = 0;
int failed = 0;

void check(bool condition, const string& text) {
    if (condition) {
        passed++;
        cout << "  [пройден] " << text << endl;
    } else {
        failed++;
        cout << "  [ПРОВАЛ]  " << text << endl;
    }
}

string readWholeFile(const string& path) {
    ifstream in(path.c_str(), ios::binary);
    stringstream buffer;
    buffer << in.rdbuf();
    return buffer.str();
}

int main() {
    cout << "SHA-256: эталонные значения" << endl;
    check(sha256("") == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
          "пустая строка");
    check(sha256("abc") == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
          "строка «abc»");
    check(sha256("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq")
          == "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1",
          "строка на два блока");
    check(sha256(string(1000000, 'a'))
          == "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0",
          "миллион букв «a»");

    const string path = "test_users.bin";
    remove(path.c_str());
    UserFile file(path);
    file.createIfMissing();
    Auth auth(file);

    cout << "Регистрация" << endl;
    check(!auth.hasUsers(), "сначала пользователей нет");
    auth.registerUser("Admin", "secret123", ROLE_ADMIN);
    auth.registerUser("analyst_1", "p@ssw0rd", ROLE_ANALYST);
    check(auth.hasUsers() && file.count() == 2, "созданы две учётные записи");

    cout << "Пароль не хранится в открытом виде" << endl;
    string content = readWholeFile(path);
    check(content.find("secret123") == string::npos, "пароль «secret123» в файле не найден");
    check(content.find("p@ssw0rd") == string::npos, "пароль «p@ssw0rd» в файле не найден");
    User stored = file.get(0);
    check(string(stored.hash).size() == 64, "хранится хеш из 64 символов");
    check(string(stored.salt).size() == 16, "хранится соль из 16 символов");

    cout << "Вход" << endl;
    User u = auth.login("admin", "secret123");
    check(u.role == ROLE_ADMIN, "верные данные: вход выполнен, роль «администратор»");
    u = auth.login("ADMIN", "secret123");
    check(string(u.login) == "admin", "регистр логина не важен");
    u = auth.login("analyst_1", "p@ssw0rd");
    check(u.role == ROLE_ANALYST, "второй пользователь входит с ролью «аналитик»");

    string msgWrongPassword;
    string msgWrongLogin;
    bool caught = false;
    try {
        auth.login("admin", "wrong_password");
    } catch (const AuthError& e) {
        caught = true;
        msgWrongPassword = e.what();
    }
    check(caught, "неверный пароль отклонён");

    caught = false;
    try {
        auth.login("nobody", "secret123");
    } catch (const AuthError& e) {
        caught = true;
        msgWrongLogin = e.what();
    }
    check(caught, "неверный логин отклонён");
    check(msgWrongLogin == msgWrongPassword, "сообщения об ошибках одинаковые");
    check(msgWrongPassword.find(stored.hash) == string::npos, "сообщение не раскрывает хеш");

    cout << "Проверка ввода" << endl;
    caught = false;
    try {
        auth.registerUser("admin", "another123", ROLE_ANALYST);
    } catch (const ValidationError& e) {
        caught = true;
        cout << "      сообщение: " << e.what() << endl;
    }
    check(caught && file.count() == 2, "повторный логин отклонён");

    caught = false;
    try {
        auth.registerUser("ab", "secret123", ROLE_ANALYST);
    } catch (const ValidationError& e) {
        caught = true;
        cout << "      сообщение: " << e.what() << endl;
    }
    check(caught, "слишком короткий логин отклонён");

    caught = false;
    try {
        auth.registerUser("логин", "secret123", ROLE_ANALYST);
    } catch (const ValidationError& e) {
        caught = true;
    }
    check(caught, "русские буквы в логине отклонены");

    caught = false;
    try {
        auth.registerUser("newuser", "123", ROLE_ANALYST);
    } catch (const ValidationError& e) {
        caught = true;
        cout << "      сообщение: " << e.what() << endl;
    }
    check(caught && file.count() == 2, "короткий пароль отклонён");

    cout << "Повторный запуск" << endl;
    UserFile again(path);
    Auth authAgain(again);
    u = authAgain.login("admin", "secret123");
    check(u.id == 1, "после перезапуска вход с прежним паролем работает");

    remove(path.c_str());
    cout << endl << "Итог: пройдено " << passed << ", провалено " << failed << endl;
    return failed == 0 ? 0 : 1;
}