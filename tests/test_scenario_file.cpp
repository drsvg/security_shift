#include <iostream>
#include <fstream>
#include <cstdio>
#include "scenario_file.h"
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

int main() {
    const string path = "test_scenarios.bin";
    remove(path.c_str());

    cout << "Создание файла" << endl;
    ScenarioFile file(path);
    check(!file.exists(), "файла ещё нет");
    file.createIfMissing();
    check(file.exists() && file.count() == 0, "создан пустой файл");

    cout << "Добавление" << endl;
    int id1 = file.add(makeScenario("Подбор пароля к SSH", TYPE_BRUTE_FORCE, 2, 15, 2,
                                    "Много неудачных входов с одного адреса за короткое время"));
    int id2 = file.add(makeScenario("Сканирование портов", TYPE_PORT_SCAN, 2, 20, 1,
                                    "Один адрес последовательно обращается к разным портам"));
    int id3 = file.add(makeScenario("Инъекция в форму входа", TYPE_SQL_INJECTION, 1, 1, 1,
                                    "В адресе запроса есть фрагмент SQL"));
    check(id1 == 1 && id2 == 2 && id3 == 3, "идентификаторы 1, 2, 3");
    check(file.count() == 3, "в файле три записи");

    cout << "Изменение на месте" << endl;
    Scenario s = file.get(file.findIndexById(2));
    s.depth = 3;
    file.update(file.findIndexById(2), s);
    check(file.get(1).depth == 3, "глубина записи 2 изменилась");
    check(file.get(0).depth == 2 && file.get(2).depth == 1, "соседние записи не затронуты");

    cout << "Удаление" << endl;
    file.removeById(2);
    check(file.count() == 2, "осталось две записи");
    check(file.findIndexById(2) == -1, "записи 2 больше нет");
    check(file.get(0).id == 1 && file.get(1).id == 3, "записи 1 и 3 на месте");
    int id4 = file.add(makeScenario("Утечка данных", TYPE_DATA_LEAK, 3, 5, 3, "Большая выгрузка"));
    check(id4 == 4, "id удалённой записи не используется повторно");

    cout << "Сохранность после перезапуска" << endl;
    ScenarioFile again(path);
    check(again.count() == 3, "новый объект видит три записи");
    check(string(again.get(0).name) == "Подбор пароля к SSH", "русский текст читается правильно");

    cout << "Ошибки ввода" << endl;
    int before = file.count();
    bool caught = false;
    try {
        file.add(makeScenario("Тест", TYPE_PORT_SCAN, 5, 10, 1, "глубина 5 недопустима"));
    } catch (const ValidationError& e) {
        caught = true;
        cout << "      сообщение: " << e.what() << endl;
    }
    check(caught && file.count() == before, "неверная глубина отклонена, файл не изменён");

    caught = false;
    try {
        string longName(200, 'a');
        makeScenario(longName, TYPE_PORT_SCAN, 1, 1, 1, "");
    } catch (const ValidationError& e) {
        caught = true;
        cout << "      сообщение: " << e.what() << endl;
    }
    check(caught, "слишком длинное название отклонено");

    caught = false;
    try {
        file.removeById(99);
    } catch (const ValidationError& e) {
        caught = true;
    }
    check(caught, "удаление несуществующей записи даёт ошибку");

    cout << "Ошибки файла" << endl;
    caught = false;
    try {
        ScenarioFile missing("нет_такого_файла.bin");
        missing.count();
    } catch (const FileError& e) {
        caught = true;
        cout << "      сообщение: " << e.what() << endl;
    }
    check(caught, "отсутствующий файл даёт FileError");

    ofstream garbage("test_garbage.bin", ios::binary);
    garbage << "это не база данных, просто текст, достаточно длинный для заголовка";
    garbage.close();
    caught = false;
    try {
        ScenarioFile bad("test_garbage.bin");
        bad.count();
    } catch (const FormatError& e) {
        caught = true;
        cout << "      сообщение: " << e.what() << endl;
    }
    check(caught, "чужой файл даёт FormatError");

    ifstream temp((path + ".tmp").c_str());
    check(!temp.good(), "временный файл после удаления не остался");

    remove(path.c_str());
    remove("test_garbage.bin");

    cout << endl << "Итог: пройдено " << passed << ", провалено " << failed << endl;
    return failed == 0 ? 0 : 1;
}