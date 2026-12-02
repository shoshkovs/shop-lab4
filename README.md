Лабораторная работа 4

Подсистема журнала для магазина и склада из работ 1–3 на C++17
Паттерны Адаптер (форматы text json csv) и Прокси (LoggingProxy), RAII для файла, operator<< для Product Order Warehouse

Для сборки нужны CMake 3.16+ и компилятор C++17

Запуск консоли команд

```sh
./start
```

Запуск тестов

```sh
./start test
```

Сценарии работ 1–3 и пять сценариев работы 4

```sh
./start demo
```

Сборка с санитайзерами

```sh
cmake -S . -B build-san -DENABLE_SANITIZERS=ON && cmake --build build-san && ctest --test-dir build-san
```

Команды журнала

```text
set_logger console
set_logger file logs.json        файл дописывается, при смене логгера закрывается
set_logger null                  журнал выключен, операции магазина работают
set_format text | json | csv
show warehouse                   остатки активного склада, строка также идет в журнал
status                           то же что show statistics
change price <id> <price>        то же что set price
```

Пример

```text
set_logger console
set_format text
add product smartphone Smartphone 100 2 0.2
[2026-12-01 08:34:19] [INFO] [USER] add product smartphone Smartphone 100 2 0.2
[2026-12-01 08:34:19] [INFO] [WAREHOUSE] warehouse Main: received 2 units of Smartphone, stock=2 | ...
```

Остальная грамматика команд не изменилась с работы 3, ее показывает help

include содержит заголовки классов
src содержит реализацию консоль и сценарии
tests содержит проверки работ 1–4
docs содержит отчет диаграмму и выводы программ

[Отчет](docs/report.md)
