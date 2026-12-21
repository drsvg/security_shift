ТЕСТ БЕЗОПАСНОСТИ - игра «Смена аналитика»
Курсовая работа по дисциплине «Программирование» (C++, Qt 6, Ubuntu 24.04)

УСТАНОВКА ИНСТРУМЕНТОВ
  sudo apt install g++ cmake qt6-base-dev fonts-dejavu-core

СБОРКА И ЗАПУСК ПРОГРАММЫ
  mkdir build && cd build
  cmake ..
  make
  ./security_shift
  (файлы данных создаются в build/data, картинки берутся из build/assets)

ПРОВЕРКИ БЕЗ ОКНА
  Ядро (файлы, хеш, генератор, очки):   make test        (в папке проекта)
  Интерфейс (вход, меню):               cd build && make test_gui_flow &&
                                        QT_QPA_PLATFORM=offscreen ./test_gui_flow
  Интерфейс (игра, итоги, разбор):      cd build && make test_gui_game &&
                                        QT_QPA_PLATFORM=offscreen ./test_gui_game
  Интерфейс (библиотека, результаты):   cd build && make test_gui_data &&
                                        QT_QPA_PLATFORM=offscreen ./test_gui_data
  Снимки экранов для записки:           cd build && make screenshots &&
                                        QT_QPA_PLATFORM=offscreen ./screenshots снимки

РОЛИ
  Администратор: библиотека сценариев (добавление, изменение, удаление, поиск,
  сортировка, фильтры, пакет смены), все результаты, удаление результатов.
  Аналитик: игра, свои результаты, рекорды всех игроков.
  Первый запуск создаёт учётную запись администратора.

УПРАВЛЕНИЕ В ИГРЕ
  Выбрать строку журнала мышью или стрелками, затем кнопка причины
  или клавиши 1-6. В тренировке: пробел - пауза.

КАРТИНКИ
  См. assets/README.txt. Без картинок программа рисует тёмный фон с сеткой.
