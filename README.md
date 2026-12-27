# Календарный калькулятор

Курсовая работа по программированию на C++17. Калькулятор считает интервал между датами, определяет возраст на выбранный день и прибавляет к дате заданное число дней.

За основу взят учебный сервер [rest-c](https://github.com/mal-corp/rest-c/tree/ecd9a17). Расчёты находятся в [variant_mine.hpp](src/modules/individual/variant_mine.hpp), обработчики запросов — в [task.hpp](src/modules/individual/task.hpp).

## Запуск на Windows

Из папки с `main.cpp` в Developer PowerShell для Visual Studio 2022 с поддержкой C++ и CMake выполните команды

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
.\build\Release\rest_server.exe
```

## Запуск на Linux

Для сборки нужны CMake 3.14 или новее, компилятор C++17 и заголовки SQLite.

```sh
cmake -S . -B build
cmake --build build
./build/rest_server
```

## Пример расчёта

Откройте [калькулятор](http://127.0.0.1:8080/), войдите как `user1` и нажмите «Рассчитать».

С 31 января до 1 марта 2024 года проходит 30 дней. В календарных единицах это 1 месяц и 1 день. Первый месяц заканчивается 29 февраля.

Результаты сохраняются в SQLite. Для запуска 20 проверок войдите как `admin1` и нажмите «20 тестов календаря». Учебные учётные записи предназначены для локального запуска.
