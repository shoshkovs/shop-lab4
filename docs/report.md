## Отчет по лабораторной работе 4

Журнал событий магазина

| | |
|---|---|
| Язык | C++17 |
| Компилятор проверки | g++ 11.4.0 Ubuntu 22.04, флаги -Wall -Wextra -Wpedantic без предупреждений |
| Сборка | CMake 3.16+ через ./start, см. README |
| Тесты | ./start test, 31 тест: 18 из работ 1–3 и 13 новых |
| Сценарии | ./start demo, сценарии работ 1–3 и пять сценариев работы 4 |

### Цель работы

Добавить в магазин из работ 1–3 журнал событий
Журнал пишет действия пользователя изменения заказов изменения цен ошибки и операции склада
Журнал выводится в консоль в файл или отключается
Формат записи text json или csv выбирается через Адаптер
Получатель и формат меняются во время работы через Прокси
Файл журнала управляется по RAII

### Как устроена подсистема

![диаграмма классов журнала](logging.svg)

[Исходник диаграммы](logging.dot) · диаграмма магазина из работы 3 [shop.svg](shop.svg)

```text
подсистема магазина -> logTo(shared_ptr<ILogger>, level, source, message)
                    -> LoggingProxy::log(LogEvent)
                         получатель выключен?  да -> ничего не делаем, даже не форматируем
                         line = formatter_->format(event)       Адаптер: text json csv
                         currentLogger_->write(line)            Console File Null
                         ошибка записи -> счетчик и stderr, операция магазина не отменяется
```

| Класс | Роль |
|---|---|
| LogEvent | timestamp в ISO 8601 level source message |
| LogLevel | INFO WARNING ERROR ALERT, toString и parseLogLevel |
| ILogFormatter | интерфейс адаптера format(LogEvent) -> string |
| TextFormatter JsonFormatter CsvFormatter | три формата, createFormatter(type) создает по имени |
| ILogger | log(LogEvent) setFormatter write(line) isEnabled getName, копирование запрещено |
| FormattedLogger | общая часть Console и File: свой formatter_ для прямого использования без прокси |
| ConsoleLogger | пишет в ostream, по умолчанию std::cout |
| FileLogger | std::ofstream открывается в конструкторе и закрывается деструктором |
| NullLogger | ничего не пишет, isEnabled false |
| LoggingProxy | владеет currentLogger_ и formatter_, меняет их на лету |
| PriceManager | меняет цену и пишет PRICE со старой и новой ценой и автором |
| ErrorHandler | пишет ERROR, вызывается из ShopFacade::execute и при ошибке разбора |
| LoggingCommandHandler | звено цепочки обязанностей для set_logger и set_format |

### Почему write отдельно от log

Прокси форматирует событие сам и передает получателю готовую строку
Если бы прокси вызывал log получателя, событие форматировалось бы второй раз
А вложенный прокси внутри прокси дал бы две записи одного события
Сейчас вложенный прокси получает write и только передает строку дальше
Это проверяет testNestedProxyWritesOneRecord: одна запись, формат внешнего прокси

ConsoleLogger и FileLogger можно использовать и без прокси: тогда log форматирует их собственный formatter_

### Где пишутся события

| Источник | Где | Что |
|---|---|---|
| USER | ShopFacade::processInput | каждая строка пользователя, кроме set_logger и set_format |
| ORDER | OrderManager::registerOrder | Order #1 created + operator<< заказа |
| ORDER | OrderManager::onOrderEvent | оплата отправка доставка отмена, ровно один раз через наблюдатель |
| PRICE | PriceManager::changePrice | price change: Laptop (id 1) old=999.99 new=850.00 (user: admin) |
| WAREHOUSE | Warehouse addProduct changeStock shipReserved transferProduct removeById и присваивание | приход отгрузка перемещение списание замена копией |
| WAREHOUSE | Warehouse::reportStock | show warehouse, строка через operator<< склада |
| ERROR | ErrorHandler::reportError | недостаток товара лимит заказов недоступная доставка ошибки ввода ошибка открытия файла |

Имена в задании и в проекте

| В задании | В проекте | Почему |
|---|---|---|
| OrderManager::changeStatus cancelOrder | OrderManager::onOrderEvent | статус меняет заказ, менеджер узнает о смене как наблюдатель из работы 2, одна точка на все переходы |
| Warehouse::removeProduct moveProduct | removeById transferProduct | имена из работы 1 сохранены |
| ShopFacade::processInput | есть, executeLine из работы 3 теперь вызывает его | |
| источник ERROR | ERROR | в примере 3 задания стоит [ORDER], в этапе 5 источник ERROR; выбран этап 5, действие видно в тексте: ship order: ... |

### Адаптер

Все три форматтера реализуют ILogFormatter и собирают строку через std::ostringstream
Text: [2025-04-07 14:23:01] [INFO] [USER] add product Smartphone, переводы строк в полях заменяются пробелом
JSON: {"timestamp":"2025-04-07T14:23:01","level":"INFO","source":"USER","message":"..."}
Сериализатор JsonObjectWriter экранирует " \ \b \f \n \r \t и управляющие символы как \u00XX во всех полях, байты UTF-8 передаются как есть
nlohmann/json не подключен: у проекта нет внешних зависимостей, а на машине проверки нет сети
CSV: 2025-04-07 14:23:01;INFO;USER;..., символы ; \n \r в полях заменяются пробелом, поэтому в строке всегда ровно три разделителя
createFormatter("json") создает форматтер по имени без учета регистра, неизвестное имя дает invalid_argument

### Прокси

LoggingProxy реализует тот же ILogger, поэтому подсистемы магазина не знают, куда и в каком виде идет журнал
setLogger и setFormatter принимают unique_ptr, владение передается прокси явно
setLoggerFromString сначала создает новый логгер и только потом заменяет старый
Если файл не открылся, бросается LogFileError, прокси продолжает писать в прежний логгер
Старый логгер уничтожается при замене, у FileLogger при этом закрывается файл
Журнал разделяют фасад склады менеджер заказов PriceManager и ErrorHandler, поэтому это shared_ptr: владение действительно общее
DeliveryProxy из работы 2 не изменен: он по-прежнему проверяет регион и кеширует стоимость, в журнал магазина он не пишет и записей не дублирует

### RAII и ошибки записи

FileLogger хранит std::ofstream как член
Файл открывается в конструкторе, при неудаче LogFileError и объект не создается
Закрывает файл деструктор ofstream: при выходе из области видимости, при исключении и при замене логгера в прокси
FileLogger нельзя копировать: копия владела бы тем же файлом, передается он только через unique_ptr
Каждая запись сбрасывается flush, после записи проверяется состояние потока, ошибка дает LogWriteError
Прокси перехватывает ошибку записи, увеличивает failedWrites_, пишет причину в stderr и не мешает операции магазина

Проверки

| Тест | Что проверяет |
|---|---|
| testFileLoggerRaiiClosesOnScopeAndException | счетчик открытых файлов после области видимости и после исключения, дозапись, ошибка открытия, static_assert запрета копирования |
| testProxyClosesOldFileAndKeepsLoggerOnOpenError | замена закрывает старый файл, при ошибке открытия остается прежний логгер |
| testWriteErrorDoesNotBreakShop | поток с badbit: прямой write бросает LogWriteError, через прокси товар добавлен, две ошибки посчитаны |

### operator<<

operator<< определен для Product (через виртуальный getInfo), Order (из работы 2) и Warehouse
toLogString(obj) превращает любой из них в текст сообщения
В журнал через него попадают товар при приходе на склад, заказ при создании и склад в show warehouse
Строка заказа считает стоимость доставки, поэтому OrderManager строит ее только если журнал включен
Явное чтение данных с проверкой ошибок осталось в InputParser из работы 3: parsePrice parseWeight parseInteger parseOrderLine, добавлен parseLogLevel

### Семантика присваивания склада

Копия склада получает имя и журнал оригинала
Присваивание other = active заменяет только товары, имя и журнал склада-приемника остаются, в журнал пишется replaced by copy of Main
Товары копируются глубоко, журнал не копируется: shared_ptr указывает на тот же прокси
testWarehouseAssignmentKeepsIdentityAndIndependence меняет товар копии и проверяет, что оригинал не изменился

### Сценарии

Полный вывод: [demo-output.txt](results/demo-output.txt), файл JSON сценария 2: [lab4-demo-logs.json](results/lab4-demo-logs.json)
Команды записаны грамматикой проекта из работы 3: у add product есть тип и вес, заказ указывает покупателя регион и доставку, номера заказов начинаются с 1

| Сценарий | Команды | Результат |
|---|---|---|
| 1 консоль text | set_logger console, set_format text, add product, create order | USER WAREHOUSE ORDER в консоли |
| 2 файл JSON | set_logger file lab4-demo-logs.json, set_format json, change price 1 850 | в консоли записей нет, в файле USER и PRICE со старой и новой ценой, после set_logger console открытых файлов 0 |
| 3 ошибка и null | ship order 1, set_logger null, cancel order 1, set_logger console, status | ERROR при отправке неоплаченного, отмена без записей, после включения USER status |
| 4 формат на лету | set_format csv, show warehouse, set_format text, show warehouse | одни и те же события в CSV и в тексте |
| 5 дополнительно | приход, цена, недостаток товара, лимит заказов, закрытый регион, отгрузка, перемещение, списание, неверный формат, недоступный файл | все пять категорий и все виды ошибок |

### Что изменено в работах 1–3

| Было | Стало | Причина |
|---|---|---|
| статический LoggingProxy::log печатал трассировку в cout | переименован в TraceLog, по умолчанию выключен, в сценариях работ 1–3 включается | имя LoggingProxy нужно прокси журнала, а одно событие не должно попадать в вывод дважды |
| Warehouse(int) | Warehouse(int, name = ""), setLogger changeStock shipReserved reportStock getStockSummary | журналу нужно имя склада, старый конструктор работает |
| фасад менял цену и остаток через Product | через PriceManager и Warehouse::changeStock | эти операции пишут журнал |
| посредник списывал резерв через Product | через Warehouse::shipReserved | отгрузку пишет склад |
| executeLine разбирал и выполнял сам | вызывает ShopFacade::processInput | журнал USER и ERROR в одном месте |
| show settings | добавлена строка Logging | видно текущий логгер и формат |
| команды | добавлены set_logger set_format show warehouse status change price | управление журналом через цепочку обязанностей |

Регресс: вывод сценариев работ 1–3 сравнен с docs/results/demo-output.txt работы 3
Отличие одно: в show settings сценария 4 работы 3 добавлена строка Logging: null, format text

### Проверка

| Что | Результат |
|---|---|
| Модульные тесты | 31/31, [unit-output.txt](results/unit-output.txt) |
| Проверка тестов поломкой кода | 4 намеренные ошибки: двойная запись в прокси, нет записи ошибок, CSV без замены ;, старый логгер не уничтожен. Каждую поймал хотя бы один тест |
| ASan и UBSan | тесты и demo без сообщений |
| ctest | не запускался на машине проверки, нет cmake, см. [ctest-output.txt](results/ctest-output.txt); список файлов в CMakeLists.txt совпадает со сборкой g++ |

Ограничения
Метка времени локальная без часового пояса, с точностью до секунды
Автор изменения цены всегда admin: входа пользователей в магазине нет
Журнал не потокобезопасен, магазин однопоточный
Данные магазина и настройки журнала после выхода не сохраняются, файл журнала остается
