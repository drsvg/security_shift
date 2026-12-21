#include "log_text.h"
#include "scenario.h"
using namespace std;

static const char* USERS[] = {
    "ivanov", "petrova", "sidorov", "kuznetsova", "operator1", "admin", "backup", "buh_irina"
};
static const int USERS_COUNT = sizeof(USERS) / sizeof(USERS[0]);

static const char* NORMAL_EVENTS[] = {
    "Вход выполнен",
    "Выход из системы",
    "Запрос страницы /index: код 200",
    "Запрос страницы /news: код 200",
    "Файл отчёта сохранён",
    "Соединение с почтовым сервером установлено",
    "Проверка доступности службы: норма",
    "Обновление списка задач",
    "Документ отправлен на печать",
    "Синхронизация времени выполнена"
};
static const int NORMAL_COUNT = sizeof(NORMAL_EVENTS) / sizeof(NORMAL_EVENTS[0]);

static const char* BENIGN_EVENTS[] = {
    "Ошибка входа: неверный пароль",
    "Плановое резервное копирование: передано 2,1 ГБ на сервер резервных копий",
    "Отклонено подключение к порту 8080: служба обновлений не запущена",
    "Вход дежурного администратора в 06:50 по заявке на плановые работы",
    "Запуск sudo по расписанию: задача резервного копирования",
    "Запрос /search?q=select: пользователь ищет слово в документах"
};
static const int BENIGN_COUNT = sizeof(BENIGN_EVENTS) / sizeof(BENIGN_EVENTS[0]);

static const int PORTS[] = {21, 22, 23, 25, 53, 80, 110, 135, 139, 143, 443, 445, 3306, 3389, 5432, 8080};
static const int PORTS_COUNT = sizeof(PORTS) / sizeof(PORTS[0]);

string makeInternalIp(Random& rng) {
    return "192.168." + to_string(rng.next(0, 3)) + "." + to_string(rng.next(2, 250));
}

string makeExternalIp(Random& rng) {
    static const int FIRST[] = {45, 91, 103, 141, 176, 185, 194, 203};
    int first = FIRST[rng.next(0, 7)];
    return to_string(first) + "." + to_string(rng.next(1, 254)) + "."
         + to_string(rng.next(1, 254)) + "." + to_string(rng.next(1, 254));
}

string makeUserName(Random& rng) {
    return USERS[rng.next(0, USERS_COUNT - 1)];
}

string normalMessage(Random& rng) {
    return NORMAL_EVENTS[rng.next(0, NORMAL_COUNT - 1)];
}

string benignMessage(Random& rng) {
    return BENIGN_EVENTS[rng.next(0, BENIGN_COUNT - 1)];
}

string incidentMessage(int type, int depth, int k, int n, Random& rng) {
    (void)rng;
    bool last = (k == n - 1);

    switch (type) {
        case TYPE_BRUTE_FORCE:
            if (depth == 1) {
                return "Ошибка входа: превышен лимит неверных паролей, учётная запись заблокирована";
            }
            if (depth == 3 && last) {
                return "Вход выполнен";  
            }
            return "Ошибка входа: неверный пароль";

        case TYPE_PORT_SCAN: {
            int port = PORTS[k % PORTS_COUNT];
            if (depth == 1) {
                return "Обнаружено сканирование: отклонено подключение к порту " + to_string(port);
            }
            if (depth == 2) {
                return "Отклонено подключение к порту " + to_string(port);
            }
            return "Соединение с портом " + to_string(port) + " закрыто без передачи данных";
        }

        case TYPE_SQL_INJECTION: {
            static const char* LEVEL1[] = {
                "Запрос /login?user=admin' OR '1'='1",
                "Запрос /login?user=admin'--",
                "Запрос /items?id=1; DROP TABLE users"
            };
            static const char* LEVEL2[] = {
                "Запрос /search?q=1' UNION SELECT password FROM users",
                "Запрос /items?id=1 AND 1=1",
                "Запрос /items?id=1 AND 1=2"
            };
            static const char* LEVEL3[] = {
                "Запрос /report?id=7: ошибка базы данных, синтаксис",
                "Запрос /report?id=7': ошибка базы данных",
                "Запрос /report?id=7: код 200, размер ответа вырос в 40 раз"
            };
            if (depth == 1) {
                return LEVEL1[k % 3];
            }
            if (depth == 2) {
                return LEVEL2[k % 3];
            }
            return LEVEL3[k % 3];
        }

        case TYPE_PRIVILEGE: {
            if (depth == 1) {
                return "sudo: пользователь guest получил права root";
            }
            if (depth == 2) {
                return (k % 2 == 0) ? "Пользователь guest добавлен в группу admin"
                                    : "Изменён владелец файла /etc/shadow";
            }
            return (k % 2 == 0) ? "Изменены права доступа к файлу /etc/sudoers"
                                : "Запущен процесс с повышенными правами";
        }

        case TYPE_DATA_LEAK: {
            if (depth == 1) {
                return "Передано 4,8 ГБ данных на внешний адрес";
            }
            if (depth == 2) {
                return "Передано " + to_string(200 + k * 150) + " МБ на внешний адрес";
            }
            if (last) {
                return "Архив отправлен по сети: размер 3,2 ГБ";
            }
            return "Чтение файла client_base_" + to_string(k + 1) + ".csv";
        }

        case TYPE_OFF_HOURS: {
            if (depth == 1) {
                return "Вход в 02:41, рабочий график 09:00-18:00";
            }
            if (depth == 2) {
                int minutes = 41 + k;
                string text = (minutes % 60 < 10 ? "0" : "") + to_string(minutes % 60);
                return "Доступ к архиву документов в 02:" + text;
            }
            return "Вход выполнен с нового устройства";
        }
    }
    return "Неизвестное событие";
}
