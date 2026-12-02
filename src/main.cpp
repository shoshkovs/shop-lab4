#include "CashbackDiscount.h"
#include "Console.h"
#include "CourierDelivery.h"
#include "DeliveryProxy.h"
#include "FreeDeliveryDiscount.h"
#include "ConsoleLogger.h"
#include "FileLogger.h"
#include "GiftDiscount.h"
#include "JsonFormatter.h"
#include "LoggingProxy.h"
#include "NullLogger.h"
#include "Operators.h"
#include "OrderManager.h"
#include "PercentDiscount.h"
#include "PickupDelivery.h"
#include "PostDelivery.h"
#include "Price.h"
#include "ProductFactory.h"
#include "ProductType.h"
#include "TextFormatter.h"
#include "TraceLog.h"
#include "Warehouse.h"

#include <cstdio>
#include <exception>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

Price rub(std::int64_t rubles) {
    return Price::fromRubles(rubles);
}

// ---------- сценарии работы 1 ----------

void printWarehouse(Warehouse& warehouse) {
    WarehouseIterator iterator = warehouse.begin();
    while (iterator != warehouse.end()) {
        std::cout << "  " << (*iterator).getInfo() << '\n';
        ++iterator;
    }
}

void lab1Scenario1() {
    std::cout << "Lab 1 scenario 1: factories and iterator\n";

    Warehouse warehouse(6);
    SmartphoneFactory smartphoneFactory;
    LaptopFactory laptopFactory;
    TShirtFactory tshirtFactory;
    JacketFactory jacketFactory;
    MilkFactory milkFactory;
    BreadFactory breadFactory;

    warehouse.addProduct(smartphoneFactory.createProduct(
        1, "Smartphone", rub(800), Quantity(5), Weight(0.2)));
    warehouse.addProduct(laptopFactory.createProduct(
        2, "Laptop", rub(1500), Quantity(3), Weight(1.7)));
    warehouse.addProduct(tshirtFactory.createProduct(
        3, "T-Shirt", rub(40), Quantity(10), Weight(0.3)));
    warehouse.addProduct(jacketFactory.createProduct(
        4, "Jacket", rub(120), Quantity(6), Weight(0.9)));
    warehouse.addProduct(milkFactory.createProduct(
        5, "Milk", rub(3), Quantity(20), Weight(1.0)));
    warehouse.addProduct(breadFactory.createProduct(
        6, "Bread", rub(2), Quantity(15), Weight(0.5)));

    printWarehouse(warehouse);
}

void lab1Scenario2() {
    std::cout << "Lab 1 scenario 2: deep copy\n";

    SmartphoneFactory factory;
    Warehouse original(2);
    original.addProduct(factory.createProduct(10, "Phone", rub(700), Quantity(4), Weight(0.2)));

    Warehouse copy(original);
    copy.findById(10)->changeQuantity(3);
    copy.findById(10)->setPrice(rub(750));

    std::cout << "  Original: " << original.findById(10)->getInfo() << '\n';
    std::cout << "  Copy:     " << copy.findById(10)->getInfo() << '\n';
}

void lab1Scenario3() {
    std::cout << "Lab 1 scenario 3: move constructor\n";

    LaptopFactory factory;
    Warehouse source(2);
    source.addProduct(factory.createProduct(20, "Laptop", rub(1200), Quantity(2), Weight(1.5)));

    Warehouse moved(std::move(source));
    std::cout << "  Source size: " << source.getSize() << '\n';
    std::cout << "  Moved size: " << moved.getSize() << '\n';
}

void lab1Scenario4() {
    std::cout << "Lab 1 scenario 4: search and removal\n";

    Warehouse warehouse(4);
    SmartphoneFactory smartphoneFactory;
    LaptopFactory laptopFactory;
    BreadFactory breadFactory;

    warehouse.addProduct(smartphoneFactory.createProduct(
        30, "Phone", rub(500), Quantity(3), Weight(0.2)));
    warehouse.addProduct(laptopFactory.createProduct(
        31, "Laptop", rub(1000), Quantity(2), Weight(1.4)));
    warehouse.addProduct(breadFactory.createProduct(
        32, "Bread", rub(2), Quantity(8), Weight(0.5)));

    Product* foundById = warehouse.findById(31);
    std::vector<Product*> electronics = warehouse.findByCategory("Electronics");
    std::vector<Product*> priceMatches = warehouse.findByPrice(rub(2));

    std::cout << "  Found by ID: " << foundById->getName() << '\n';
    std::cout << "  Electronics: " << electronics.size() << '\n';
    std::cout << "  Products with price 2.00: " << priceMatches.size() << '\n';

    warehouse.removeById(31);
    warehouse.removeByIndex(0);
    std::cout << "  Size after removal: " << warehouse.getSize() << '\n';
}

void lab1Scenario5() {
    std::cout << "Lab 1 scenario 5: product transfer\n";

    MilkFactory factory;
    Warehouse first(2);
    Warehouse second(2);
    first.addProduct(factory.createProduct(40, "Milk", rub(3), Quantity(10), Weight(1.0)));

    Product* milk = first.findById(40);
    milk->transferTo(second);
    milk->changeQuantity(-2);
    milk->setPrice(rub(4));

    std::cout << "  First warehouse size: " << first.getSize() << '\n';
    std::cout << "  Second warehouse: " << milk->getInfo() << '\n';
}

// ---------- сценарии работы 2 ----------

const std::vector<std::string> serviceRegions = {"Saint Petersburg", "Moscow"};

std::shared_ptr<OrderItem> makeItem(int id, const std::string& name, double weight,
                                    std::int64_t price, int quantity) {
    return std::make_shared<OrderItem>(id, ProductType::getType(name, "Demo", Weight(weight)),
                                       Quantity(quantity), rub(price));
}

std::shared_ptr<OrderItem> book(int id, int quantity) {
    return makeItem(id, "Book", 0.5, 800, quantity);
}

void printOrder(const std::string& label, const Order& order) {
    std::ostringstream line;
    line << order;
    std::cout << "  " << label << line.str() << '\n';
}

void lab2Scenario1() {
    std::cout << "Lab 2 scenario 1: create order and apply percent discount\n";

    OrderManager manager(5);
    Order& order = manager.createOrder(
        "Anna", {book(1, 2), makeItem(2, "Laptop", 2.0, 60000, 1)});
    printOrder("Before: ", order);

    PercentDiscount percent(10);
    order + percent;
    printOrder("After:  ", order);
}

void lab2Scenario2() {
    std::cout << "Lab 2 scenario 2: choose delivery through proxy\n";

    std::shared_ptr<DeliveryProxy> post = std::make_shared<DeliveryProxy>(
        std::make_shared<PostDelivery>(), serviceRegions);
    std::shared_ptr<DeliveryProxy> courier = std::make_shared<DeliveryProxy>(
        std::make_shared<CourierDelivery>(), serviceRegions);

    OrderManager manager(5);
    Order& order = manager.createOrder("Boris", {makeItem(3, "Dumbbell", 6.0, 3000, 2)});
    std::cout << "  Weight: " << order.getTotalWeight().getValue() << " kg\n";

    try {
        *post << order;
    } catch (const std::exception& error) {
        std::cout << "  Post rejected: " << error.what() << '\n';
    }
    *courier << order;
    printOrder("Courier " + courier->getEstimatedTime() + ": ", order);
    order.getTotalPrice();
    std::cout << "  Cost requests: 3, real calculations: "
              << courier->getRealCostCalls() << '\n';

    Order& remote = manager.createOrder("Boris", {book(4, 1)}, "Vladivostok");
    const bool remoteAvailable = courier->isAvailable(remote);
    std::cout << "  Courier to Vladivostok: " << (remoteAvailable ? "yes" : "no") << '\n';
}

void lab2Scenario3() {
    std::cout << "Lab 2 scenario 3: status change notifies manager\n";

    std::shared_ptr<PickupDelivery> pickup = std::make_shared<PickupDelivery>();
    OrderManager manager(5);
    Order& order = manager.createOrder("Vera", {book(5, 3)});
    *pickup << order;

    std::cout << "  Turnover before: " << manager.getTurnover().toString() << '\n';
    manager.updateStatus(order.getId(), OrderStatus::Paid);
    std::cout << "  Turnover after paid: " << manager.getTurnover().toString() << '\n';
    manager.updateStatus(order.getId(), OrderStatus::Shipped);
    manager.updateStatus(order.getId(), OrderStatus::Delivered);
    std::cout << "  Active orders of Vera: " << manager.getActiveOrders("Vera") << '\n';
    printOrder("", order);
}

void lab2Scenario4() {
    std::cout << "Lab 2 scenario 4: several discounts on one order\n";

    std::shared_ptr<DeliveryProxy> courier = std::make_shared<DeliveryProxy>(
        std::make_shared<CourierDelivery>(), serviceRegions);
    OrderManager manager(5);
    Order& order = manager.createOrder("Gleb", {book(6, 5)});
    *courier << order;
    printOrder("Before: ", order);

    PercentDiscount percent(10);
    CashbackDiscount cashback(5);
    FreeDeliveryDiscount freeDelivery;
    GiftDiscount gift(100, "Mug", Weight(0.3));
    order + percent + cashback + freeDelivery + gift;

    printOrder("After:  ", order);
    std::cout << "  Applied:";
    for (const std::string& name : order.getDiscounts()) {
        std::cout << " [" << name << ']';
    }
    std::cout << '\n';
}

void lab2Scenario5() {
    std::cout << "Lab 2 scenario 5: cancel order and free active limit\n";

    std::shared_ptr<PickupDelivery> pickup = std::make_shared<PickupDelivery>();
    OrderManager manager(2);
    Order& first = manager.createOrder("Dina", {book(7, 1)});
    manager.createOrder("Dina", {makeItem(8, "Mug", 0.3, 400, 1)});
    *pickup << first;
    manager.updateStatus(first.getId(), OrderStatus::Paid);
    std::cout << "  Active: " << manager.getActiveOrders("Dina")
              << ", turnover: " << manager.getTurnover().toString() << '\n';

    try {
        manager.createOrder("Dina", {book(9, 1)});
    } catch (const std::exception& error) {
        std::cout << "  Third order rejected: " << error.what() << '\n';
    }

    manager.updateStatus(first.getId(), OrderStatus::Cancelled);
    std::cout << "  After cancel active: " << manager.getActiveOrders("Dina")
              << ", turnover: " << manager.getTurnover().toString() << '\n';
    manager.createOrder("Dina", {book(10, 1)});
    manager.createOrder("Egor", {makeItem(11, "Mug", 0.3, 400, 2)});
    std::cout << "  Active: " << manager.getActiveOrders("Dina")
              << ", customers: " << manager.getCustomerCount() << '\n';
}

// ---------- сценарии работы 3 через команды ----------

void run(ShopFacade& shop, const CommandHandler& chain, const std::string& line) {
    std::cout << "> " << line << '\n';
    const std::string result = executeLine(shop, chain, line);
    // строки результата с отступом, чтобы отличать их от логов
    std::istringstream lines(result);
    std::string text;
    while (std::getline(lines, text)) {
        std::cout << "  " << text << '\n';
    }
}

// сценарии работы 3 показывают прежнюю трассировку, журнал работы 4 в них выключен
std::shared_ptr<LoggingProxy> silentJournal() {
    return std::make_shared<LoggingProxy>(std::make_unique<NullLogger>(),
                                          std::make_unique<TextFormatter>());
}

void scenario1() {
    std::cout << "Scenario 1: product commands through chain, command and facade\n";
    ShopFacade shop(5, 3, 3, silentJournal());
    std::unique_ptr<CommandHandler> chain = makeCommandChain();
    run(shop, *chain, "add product Smartphone \"Учебный телефон\" 1000.00 3 0.2");
    run(shop, *chain, "add product milk Milk 89.90 20 1");
    run(shop, *chain, "set price 2 95.5");
    run(shop, *chain, "change stock 2 -5");
    run(shop, *chain, "transfer product 2");
    run(shop, *chain, "show products");
    run(shop, *chain, "use warehouse 2");
    run(shop, *chain, "show products");
    run(shop, *chain, "remove product 2");
    run(shop, *chain, "use warehouse 1");
    run(shop, *chain, "copy warehouse");
}

void scenario2() {
    std::cout << "Scenario 2: reservation, price snapshot and payment once\n";
    ShopFacade shop(5, 3, 3, silentJournal());
    std::unique_ptr<CommandHandler> chain = makeCommandChain();
    run(shop, *chain, "add product Smartphone \"Учебный телефон\" 1000.00 3 0.2");
    run(shop, *chain, "create order \"Анна\" \"Saint Petersburg\" 1:2 courier");
    run(shop, *chain, "create order \"Борис\" \"Moscow\" 1:2 courier");
    run(shop, *chain, "set price 1 1500.00");
    run(shop, *chain, "show orders");
    run(shop, *chain, "confirm payment 1");
    run(shop, *chain, "confirm payment 1");
    run(shop, *chain, "show statistics");
    run(shop, *chain, "ship order 1");
    run(shop, *chain, "confirm delivery 1");
    run(shop, *chain, "show products");
    run(shop, *chain, "show statistics");
}

void scenario3() {
    std::cout << "Scenario 3: cancel once and atomic multi-line order\n";
    ShopFacade shop(5, 3, 3, silentJournal());
    std::unique_ptr<CommandHandler> chain = makeCommandChain();
    run(shop, *chain, "add product laptop \"Ноутбук\" 60000 2 2.0");
    run(shop, *chain, "add product bread Bread 50 1 0.5");
    run(shop, *chain, "create order \"Вера\" \"Moscow\" 1:1 2:2 post");
    run(shop, *chain, "show products");
    run(shop, *chain, "create order \"Вера\" \"Moscow\" 1:1 2:1 post percent");
    run(shop, *chain, "confirm payment 1");
    run(shop, *chain, "show statistics");
    run(shop, *chain, "cancel order 1");
    run(shop, *chain, "cancel order 1");
    run(shop, *chain, "show products");
    run(shop, *chain, "show statistics");
}

void scenario4() {
    std::cout << "Scenario 4: delivery availability through DeliveryProxy\n";
    ShopFacade shop(5, 3, 3, silentJournal());
    std::unique_ptr<CommandHandler> chain = makeCommandChain();
    run(shop, *chain, "add product jacket Jacket 4990 5 0.9");
    run(shop, *chain, "create order \"Глеб\" \"Vladivostok\" 1:1 courier");
    run(shop, *chain, "create order \"Глеб\" \"Vladivostok\" 1:1 pickup gift");
    run(shop, *chain, "create order \"Глеб\" \"Moscow\" 1:2 courier cashback");
    run(shop, *chain, "confirm payment 2");
    run(shop, *chain, "close region Moscow");
    run(shop, *chain, "show settings");
    run(shop, *chain, "ship order 2");
    run(shop, *chain, "open region Moscow");
    run(shop, *chain, "ship order 2");
}

void scenario5() {
    std::cout << "Scenario 5: input errors and protected reservations\n";
    ShopFacade shop(5, 3, 3, silentJournal());
    std::unique_ptr<CommandHandler> chain = makeCommandChain();
    run(shop, *chain, "add product tshirt \"Футболка\" 1200 4 0.3");
    run(shop, *chain, "create order \"Дина\" \"Moscow\" 1:3 pickup");
    run(shop, *chain, "buy everything");
    run(shop, *chain, "add product tshirt Shirt -5 4 0.3");
    run(shop, *chain, "set price 1 12.345");
    run(shop, *chain, "create order \"Дина\" \"Moscow\" 1:x pickup");
    run(shop, *chain, "ship order 99");
    run(shop, *chain, "remove product 1");
    run(shop, *chain, "change stock 1 -2");
    run(shop, *chain, "transfer product 1");
    run(shop, *chain, "create order \"Дина\" \"Moscow\" 1:2 drone");
    run(shop, *chain, "show products");
    run(shop, *chain, "show orders");
}

// ---------- сценарии работы 4: журнал через LoggingProxy ----------

// команда лабораторной 4 печатается без отступа результата: журнал идет в тот же cout
void step(ShopFacade& shop, const std::string& line) {
    std::cout << "> " << line << '\n';
    const std::string result = shop.processInput(line);
    std::istringstream lines(result);
    std::string text;
    while (std::getline(lines, text)) {
        std::cout << "  = " << text << '\n';
    }
}

void printFile(const std::string& path) {
    std::ifstream input(path);
    if (!input) {
        std::cout << "  (cannot read " << path << ")\n";
        return;
    }
    std::string line;
    while (std::getline(input, line)) {
        std::cout << "  file| " << line << '\n';
    }
}

void lab4Scenario1() {
    std::cout << "Lab 4 scenario 1: console logger, text format\n";
    ShopFacade shop(5, 3, 3);
    step(shop, "set_logger console");
    step(shop, "set_format text");
    step(shop, "add product smartphone Smartphone 100 2 0.2");
    step(shop, "create order \"Анна\" \"Saint Petersburg\" 1:1 courier");
}

void lab4Scenario2() {
    std::cout << "Lab 4 scenario 2: file logger, JSON format\n";
    const std::string path = "lab4-demo-logs.json";
    std::remove(path.c_str());
    ShopFacade shop(5, 3, 3);
    step(shop, "set_logger null");
    step(shop, "add product laptop Laptop 999.99 3 1.7");
    step(shop, "set_logger file " + path);
    step(shop, "set_format json");
    step(shop, "change price 1 850");
    // кавычки и обратная косая в сообщении экранирует JsonFormatter
    step(shop, "add product tshirt \"Футболка C:\\лето\" 1200 4 0.3");
    // замена логгера закрывает файл, после этого его можно читать целиком
    step(shop, "set_logger console");
    std::cout << "  open log files: " << FileLogger::getOpenFileCount() << '\n';
    std::cout << "  content of " << path << ":\n";
    printFile(path);
}

void lab4Scenario3() {
    std::cout << "Lab 4 scenario 3: error logging, null logger and back\n";
    ShopFacade shop(5, 3, 3);
    step(shop, "add product jacket Jacket 4990 5 0.9");
    step(shop, "create order \"Глеб\" \"Moscow\" 1:1 courier");
    step(shop, "ship order 1");
    step(shop, "set_logger null");
    step(shop, "cancel order 1");
    step(shop, "set_logger console");
    step(shop, "status");
}

void lab4Scenario4() {
    std::cout << "Lab 4 scenario 4: switch format on the fly through the proxy\n";
    ShopFacade shop(5, 3, 3);
    step(shop, "set_logger null");
    step(shop, "add product smartphone Smartphone 1000 1 0.2");
    step(shop, "add product milk Milk 89.90 10 1");
    step(shop, "add product tshirt TShirt 1200 25 0.3");
    step(shop, "set_logger console");
    step(shop, "set_format csv");
    step(shop, "show warehouse");
    step(shop, "set_format text");
    step(shop, "show warehouse");
}

void lab4Scenario5() {
    std::cout << "Lab 4 scenario 5: all categories, errors and limits\n";
    ShopFacade shop(5, 3, 1);
    step(shop, "add product milk Milk 89.90 3 1");
    step(shop, "change stock 1 7");
    step(shop, "set price 1 95");
    step(shop, "create order \"Дина\" \"Moscow\" 1:4 post");
    step(shop, "create order \"Ирина\" \"Moscow\" 1:20 post");
    step(shop, "create order \"Дина\" \"Moscow\" 1:1 post");
    step(shop, "confirm payment 1");
    step(shop, "close region Moscow");
    step(shop, "ship order 1");
    step(shop, "open region Moscow");
    step(shop, "ship order 1");
    step(shop, "add product bread Bread 50 4 0.5");
    step(shop, "transfer product 2");
    step(shop, "change stock 1 -2");
    step(shop, "change stock 1 -100");
    step(shop, "set_format xml");
    step(shop, "set_logger file \"/no/such/dir/shop.log\"");
    step(shop, "show settings");
}

int main(int argc, char* argv[]) {
    if (argc > 2 || (argc == 2 && std::string(argv[1]) != "--demo" &&
                     std::string(argv[1]) != "--help")) {
        std::cerr << "Usage: shop_demo [--demo|--help]\n";
        return 2;
    }
    if (argc == 2 && std::string(argv[1]) == "--help") {
        std::cout << "Default: interactive command console.\n"
                     "--demo: scenarios of labs 1, 2 and 3 with trace, then lab 4.\n";
        return 0;
    }
    try {
        if (argc == 1) {
            return runConsole();
        }
        // прежние сценарии печатают отладочную трассировку как в работе 3
        TraceLog::setEnabled(true);
        lab1Scenario1();
        lab1Scenario2();
        lab1Scenario3();
        lab1Scenario4();
        lab1Scenario5();
        lab2Scenario1();
        lab2Scenario2();
        lab2Scenario3();
        lab2Scenario4();
        lab2Scenario5();
        scenario1();
        scenario2();
        scenario3();
        scenario4();
        scenario5();
        TraceLog::setEnabled(false);
        std::cout << "Product types in pool: " << ProductType::getPoolSize() << '\n';
        lab4Scenario1();
        lab4Scenario2();
        lab4Scenario3();
        lab4Scenario4();
        lab4Scenario5();
        return 0;
    } catch (const std::exception& exception) {
        std::cerr << "Error: " << exception.what() << '\n';
        return 1;
    }
}
