#include <iostream>
#include <fstream>
#include <sstream>
#include <cstdio>
#include "query.h"
#include "text_utils.h"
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

string idsOf(const vector<Scenario>& list) {
    string result;
    for (size_t i = 0; i < list.size(); i++) {
        if (i > 0) {
            result += ",";
        }
        result += to_string(list[i].id);
    }
    return result;
}

int main() {
    const string path = "test_q_source.bin";
    const string second = "test_q_second.bin";
    remove(path.c_str());
    remove(second.c_str());

    ScenarioFile file(path);
    file.createIfMissing();
    file.add(makeScenario("Подбор пароля к SSH", TYPE_BRUTE_FORCE, 2, 15, 2, "-"));
    file.add(makeScenario("Сканирование портов сервера", TYPE_PORT_SCAN, 2, 20, 1, "-"));
    file.add(makeScenario("Инъекция в форму входа", TYPE_SQL_INJECTION, 1, 1, 1, "-"));
    file.add(makeScenario("Повышение прав через sudo", TYPE_PRIVILEGE, 3, 6, 4, "-"));
    file.add(makeScenario("Выгрузка базы клиентов", TYPE_DATA_LEAK, 3, 8, 3, "-"));
    file.add(makeScenario("Вход ночью с нового адреса", TYPE_OFF_HOURS, 3, 4, 5, "-"));
    file.add(makeScenario("Быстрый перебор паролей", TYPE_BRUTE_FORCE, 1, 10, 1, "-"));
    file.add(makeScenario("Медленное сканирование", TYPE_PORT_SCAN, 3, 12, 6, "-"));

    cout << "Регистр русских букв" << endl;
    check(toLowerRu("ПОДБОР Пароля Ёж ABC") == "подбор пароля ёж abc", "заглавные буквы переведены");

    cout << "Поиск по ключу" << endl;
    Scenario found;
    check(findScenarioById(file, 4, found) && string(found.name) == "Повышение прав через sudo",
          "сценарий 4 найден");
    check(!findScenarioById(file, 99, found), "несуществующий номер: не найден");

    cout << "Поиск по названию (без массива)" << endl;
    ScenarioFilter byText;
    byText.text = "ПАРОЛ";
    string foundIds;
    int index = findNextIndex(file, byText, 0);
    while (index != -1) {
        foundIds += to_string(file.get(index).id) + ";";
        index = findNextIndex(file, byText, index + 1);
    }
    check(foundIds == "1;7;", "«ПАРОЛ» без учёта регистра находит сценарии 1 и 7");
    byText.text = "нет такого слова";
    check(findNextIndex(file, byText, 0) == -1, "при отсутствии совпадений результат -1");

    cout << "Фильтрация" << endl;
    ScenarioFilter f;
    f.type = TYPE_BRUTE_FORCE;
    check(idsOf(loadScenarios(file, f)) == "1,7", "тип «подбор пароля»: 1, 7");
    f = ScenarioFilter();
    f.minDepth = 3;
    check(idsOf(loadScenarios(file, f)) == "4,5,6,8", "глубина 3: 4, 5, 6, 8");
    f.type = TYPE_PORT_SCAN;
    check(idsOf(loadScenarios(file, f)) == "8", "сканирование и глубина 3: только 8");
    f = ScenarioFilter();
    check(loadScenarios(file, f).size() == 8, "пустое условие подходит всем записям");

    cout << "Сортировка" << endl;
    vector<Scenario> list = loadScenarios(file, ScenarioFilter());
    sortScenarios(list, SORT_BY_DEPTH, true);
    check(idsOf(list) == "3,7,1,2,4,5,6,8", "по глубине, по возрастанию");
    sortScenarios(list, SORT_BY_DEPTH, false);
    check(idsOf(list) == "8,6,5,4,2,1,7,3", "по глубине, по убыванию");
    sortScenarios(list, SORT_BY_NAME, true);
    check(idsOf(list) == "7,6,5,3,8,4,1,2", "по названию, по алфавиту");
    sortScenarios(list, SORT_BY_LINES, true);
    check(idsOf(list) == "3,6,4,5,7,8,1,2", "по числу строк");
    sortScenarios(list, SORT_BY_ID, true);
    check(idsOf(list) == "1,2,3,4,5,6,7,8", "по номеру");

    bool caught = false;
    try {
        sortScenarios(list, 99, true);
    } catch (const ValidationError& e) {
        caught = true;
    }
    check(caught, "неизвестное поле сортировки отклонено");

    cout << "Второй файл" << endl;
    string sourceBefore = readWholeFile(path);
    f = ScenarioFilter();
    f.type = TYPE_BRUTE_FORCE;
    int copied = buildSelection(file, second, f);
    check(copied == 2, "в файл записано 2 сценария");
    check(readWholeFile(path) == sourceBefore, "исходный файл не изменился (байт в байт)");

    ScenarioFile reopened(second);
    check(reopened.count() == 2 && reopened.get(0).id == 1 && reopened.get(1).id == 7,
          "второй файл открыт заново: записи 1 и 7 с прежними номерами");
    check(string(reopened.get(1).name) == "Быстрый перебор паролей", "текст записей сохранён");

    f = ScenarioFilter();
    f.minDepth = 3;
    copied = buildSelection(file, second, f);
    ScenarioFile rebuilt(second);
    check(copied == 4 && rebuilt.count() == 4 && rebuilt.findIndexById(1) == -1,
          "повторное формирование заменяет прежнее содержимое");

    f = ScenarioFilter();
    f.type = TYPE_SQL_INJECTION;
    f.minDepth = 3;
    copied = buildSelection(file, second, f);
    ScenarioFile empty(second);
    check(copied == 0 && empty.count() == 0, "если ничего не подошло, файл корректный и пустой");

    cout << "Ошибки" << endl;
    f = ScenarioFilter();
    f.minDepth = 3;
    f.maxDepth = 1;
    caught = false;
    try {
        buildSelection(file, second, f);
    } catch (const ValidationError& e) {
        caught = true;
        cout << "      сообщение: " << e.what() << endl;
    }
    check(caught, "неверное условие отклонено");

    caught = false;
    try {
        buildSelection(file, path, ScenarioFilter());
    } catch (const ValidationError& e) {
        caught = true;
        cout << "      сообщение: " << e.what() << endl;
    }
    check(caught && readWholeFile(path) == sourceBefore, "нельзя записать второй файл поверх исходного");

    ifstream temp((second + ".tmp").c_str());
    check(!temp.good(), "временный файл не остался");

    remove(path.c_str());
    remove(second.c_str());
    cout << endl << "Итог: пройдено " << passed << ", провалено " << failed << endl;
    return failed == 0 ? 0 : 1;
}