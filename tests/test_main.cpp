#include "TestHarness.h"

#include "Bread.h"
#include "CashbackDiscount.h"
#include "CommandErrors.h"
#include "CommandHandler.h"
#include "Console.h"
#include "ConsoleLogger.h"
#include "CsvFormatter.h"
#include "ErrorHandler.h"
#include "FileLogger.h"
#include "FormatterFactory.h"
#include "JsonFormatter.h"
#include "LogErrors.h"
#include "LoggingCommands.h"
#include "LoggingProxy.h"
#include "NullLogger.h"
#include "PriceManager.h"
#include "TextFormatter.h"
#include "CourierDelivery.h"
#include "DeliveryProxy.h"
#include "FreeDeliveryDiscount.h"
#include "GiftDiscount.h"
#include "InfoCommands.h"
#include "InputParser.h"
#include "Jacket.h"
#include "Laptop.h"
#include "Milk.h"
#include "Operators.h"
#include "OrderCommands.h"
#include "OrderManager.h"
#include "OrderMediator.h"
#include "PercentDiscount.h"
#include "PickupDelivery.h"
#include "PostDelivery.h"
#include "ProductCommands.h"
#include "ProductFactory.h"
#include "ProductType.h"
#include "ShopFacade.h"
#include "Smartphone.h"
#include "TShirt.h"
#include "Warehouse.h"

#include <cmath>
#include <cstdio>
#include <exception>
#include <fstream>
#include <type_traits>
#include <iostream>
#include <limits>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

const std::vector<std::string> regions = {"Saint Petersburg"};

Price rub(std::int64_t rubles) {
    return Price::fromRubles(rubles);
}

bool same(double left, double right) {
    return std::fabs(left - right) < 1e-9;
}

std::unique_ptr<Product> phone(int id, std::int64_t price, int quantity) {
    return SmartphoneFactory().createProduct(id, "Phone", rub(price), Quantity(quantity),
                                             Weight(0.2));
}

std::shared_ptr<OrderItem> makeItem(int id, const std::string& name, double weight,
                                    std::int64_t price, int quantity) {
    return std::make_shared<OrderItem>(id, ProductType::getType(name, "Test", Weight(weight)),
                                       Quantity(quantity), rub(price));
}

std::shared_ptr<OrderItem> book(int id, int quantity) {
    return makeItem(id, "Book", 0.5, 800, quantity);
}

// ---------- работа 1 ----------

void testValueClassesValidateAndChangeValues() {
    Price price = Price::fromRubles(500);
    check(price.getValue() == 50000, "500 RUB is 50000 kopecks");
    check(price.toString() == "500.00", "price is shown in rubles");
    check(Price(5).toString() == "0.05", "kopecks are padded");
    check(Price(999).percentOf(10) == Price(100), "10% of 9.99 rounds to 1.00");
    check((rub(2) * 3 + rub(1)) == rub(7), "price arithmetic");
    expectThrows<std::invalid_argument>([] { Price(-1); }, "negative price");
    expectThrows<std::invalid_argument>([] { rub(1) - rub(2); }, "negative result");

    Quantity quantity(5);
    quantity.change(-2);
    check(quantity.getValue() == 3, "quantity.getValue() == 3");
    expectThrows<std::invalid_argument>([&] { quantity.change(-4); }, "negative quantity");
    expectThrows<std::overflow_error>(
        [&] { quantity.change(std::numeric_limits<int>::max()); }, "quantity overflow");
    check(quantity.getValue() == 3, "failed change keeps value");

    Weight weight(0.0);
    weight.setValue(1.5);
    check(weight.getValue() == 1.5, "weight.getValue() == 1.5");
    expectThrows<std::invalid_argument>([] { Weight(-0.1); }, "negative weight");
}

void testAllFactoriesCreateTheCorrectProduct() {
    const Quantity quantity(2);
    const Weight weight(0.5);
    std::unique_ptr<Product> products[] = {
        SmartphoneFactory().createProduct(101, "Phone", rub(100), quantity, weight),
        LaptopFactory().createProduct(102, "Laptop", rub(200), quantity, weight),
        TShirtFactory().createProduct(103, "T-Shirt", rub(30), quantity, weight),
        JacketFactory().createProduct(104, "Jacket", rub(80), quantity, weight),
        MilkFactory().createProduct(105, "Milk", rub(3), quantity, weight),
        BreadFactory().createProduct(106, "Bread", rub(2), quantity, weight),
    };
    check(dynamic_cast<Smartphone*>(products[0].get()) != nullptr, "Smartphone");
    check(dynamic_cast<Laptop*>(products[1].get()) != nullptr, "Laptop");
    check(dynamic_cast<TShirt*>(products[2].get()) != nullptr, "TShirt");
    check(dynamic_cast<Jacket*>(products[3].get()) != nullptr, "Jacket");
    check(dynamic_cast<Milk*>(products[4].get()) != nullptr, "Milk");
    check(dynamic_cast<Bread*>(products[5].get()) != nullptr, "Bread");
    check(products[0]->getId() == 101, "ID passed to factory");
    check(products[0]->getPrice() == rub(100), "price passed as Price");
    check(products[5]->getCategory() == "Food", "category from hierarchy");
}

void testWarehouseValidatesCapacityAndNullProducts() {
    for (int capacity : {0, -1, (-2147483647 - 1)}) {
        expectThrows<std::invalid_argument>([capacity] { Warehouse invalid(capacity); },
                                            "non-positive capacity");
    }
    Warehouse warehouse(1);
    expectThrows<std::invalid_argument>([&] { warehouse.addProduct(nullptr); },
                                        "null product");
    warehouse.addProduct(phone(301, 2, 1));
    expectThrows<std::overflow_error>([&] { warehouse.addProduct(phone(302, 2, 1)); },
                                      "warehouse is full");
}

void testWarehouseRuleOfFiveKeepsDeepCopiesIndependent() {
    Warehouse original(3);
    original.addProduct(phone(401, 100, 2));

    Warehouse copy(original);
    copy.findById(401)->changeQuantity(5);
    check(original.findById(401)->getQuantity().getValue() == 2, "original unchanged");
    check(copy.findById(401)->getQuantity().getValue() == 7, "copy changed");
    check(original.findById(401) != copy.findById(401), "different objects");

    Warehouse assigned(1);
    assigned = original;
    check(assigned.findById(401) != original.findById(401), "copy assignment");
    Warehouse* sameAssigned = &assigned;
    assigned = *sameAssigned;
    check(assigned.getSize() == 1U, "self assignment");

    Product* beforeMove = copy.findById(401);
    Warehouse moved(std::move(copy));
    check(moved.findById(401) == beforeMove, "move keeps the same product");
    check(copy.getSize() == 0U, "source is empty after move");

    Warehouse moveAssigned(2);
    moveAssigned = std::move(moved);
    check(moveAssigned.findById(401) == beforeMove, "move assignment keeps product");
    check(moved.getSize() == 0U, "moved.getSize() == 0U");
}

void testIteratorsTraverseMutableAndConstWarehouses() {
    Warehouse warehouse(2);
    warehouse.addProduct(phone(501, 2, 1));
    warehouse.addProduct(phone(502, 3, 2));

    WarehouseIterator iterator = warehouse.begin();
    check((*iterator).getId() == 501, "first product");
    ++iterator;
    check((*iterator).getId() == 502, "second product");
    ++iterator;
    check(iterator == warehouse.end(), "end reached");

    const Warehouse& constant = warehouse;
    int total = 0;
    for (ConstWarehouseIterator it = constant.begin(); it != constant.end(); ++it) {
        total += (*it).getQuantity().getValue();
    }
    check(total == 3, "const iteration");
}

// ---------- работа 2 ----------

void testFlyweightSharesProductTypes() {
    std::shared_ptr<ProductType> first = ProductType::getType("Book", "Test", Weight(0.5));
    std::shared_ptr<ProductType> second = ProductType::getType("Book", "Test", Weight(0.5));
    std::shared_ptr<ProductType> heavier = ProductType::getType("Book", "Test", Weight(0.9));
    check(first == second, "same data returns the same object");
    check(first != heavier, "different weight is another type");

    Warehouse warehouse(1);
    warehouse.addProduct(phone(1, 1000, 5));
    check(ProductType::getType(*warehouse.findById(1)) ==
              ProductType::getType("Phone", "Electronics", Weight(0.2)),
          "catalog product maps to flyweight");

    OrderItem item(1, first, Quantity(3), rub(800));
    check(same(item.getWeight().getValue(), 1.5), "weight = unit weight * quantity");
    check(item.getTotalPrice() == rub(2400), "price = unit price * quantity");
    expectThrows<std::invalid_argument>(
        [&] { OrderItem(1, first, Quantity(0), rub(1)); }, "ordered quantity positive");
}

void testDeliveryStrategiesAndProxy() {
    Order light(1, "Anna", "Saint Petersburg");
    light.addItem(book(1, 2));
    Order heavy(2, "Anna", "Saint Petersburg");
    heavy.addItem(makeItem(2, "Dumbbell", 6.0, 3000, 2));
    Order remote(3, "Anna", "Vladivostok");
    remote.addItem(book(3, 1));

    CourierDelivery courier;
    PickupDelivery pickup;
    PostDelivery post;
    check(courier.getCost(light) == rub(500), "courier cost");
    check(pickup.getCost(heavy) == rub(0), "pickup is free");
    check(post.getCost(light) == rub(200), "post cost");
    check(!post.isAvailable(heavy), "post limit 10 kg");
    check(courier.isAvailable(heavy), "courier limit 20 kg");
    expectThrows<std::invalid_argument>([&] { post.getCost(heavy); }, "post too heavy");

    DeliveryProxy proxy(std::make_shared<CourierDelivery>(), regions);
    check(!proxy.isAvailable(remote), "proxy checks region");
    check(proxy.getCost(light) == rub(500), "proxy returns real cost");
    proxy.getCost(light);
    check(proxy.getRealCostCalls() == 1, "second request is cached");
    light.addItem(book(4, 1));
    proxy.getCost(light);
    check(proxy.getRealCostCalls() == 2, "new weight resets cache");

    proxy.setRegionServed("Saint Petersburg", false);
    check(!proxy.isAvailable(light), "closed region is unavailable");
    expectThrows<std::invalid_argument>([&] { proxy.getCost(light); },
                                        "no cost for closed region");
    proxy.setRegionServed("Saint Petersburg", true);
    proxy.getCost(light);
    check(proxy.getRealCostCalls() == 3, "settings change drops cache");
}

void testDiscountStrategies() {
    std::shared_ptr<CourierDelivery> courier = std::make_shared<CourierDelivery>();
    Order order(1, "Boris", "Saint Petersburg");
    order.addItem(book(1, 5));
    order.setDelivery(courier);
    check(order.getTotalPrice() == rub(4500), "4000 goods + 500 delivery");

    order.applyDiscount(PercentDiscount(10));
    check(order.getItemsPrice() == rub(3600), "10 percent off");
    order.applyDiscount(CashbackDiscount(5));
    check(order.getBonus() == rub(180), "5 percent to bonus");
    order.applyDiscount(FreeDeliveryDiscount());
    check(order.getDeliveryCost() == rub(0), "delivery became free");
    order.applyDiscount(GiftDiscount(50, "Mug", Weight(0.3)));
    check(order.getItems().size() == 2, "gift added");
    check(order.getItemsPrice() == rub(3600), "gift is free");
    check(order.getDiscounts().size() == 4, "four discounts recorded");
    expectThrows<std::invalid_argument>([] { PercentDiscount(150); }, "percent above 100");
}

void testObserverUpdatesManager() {
    std::shared_ptr<PickupDelivery> pickup = std::make_shared<PickupDelivery>();
    OrderManager manager(2);
    Order& first = manager.createOrder("Vera", {book(1, 2)});
    Order& second = manager.createOrder("Vera", {book(2, 1)});
    manager.createOrder("Gleb", {book(3, 1)});
    check(manager.getCustomerCount() == 2, "two unique customers");
    expectThrows<std::overflow_error>(
        [&] { manager.createOrder("Vera", {book(4, 1)}); }, "active order limit");

    first.setDelivery(pickup);
    manager.updateStatus(first.getId(), OrderStatus::Paid);
    check(manager.getTurnover() == rub(1600), "paid order adds turnover");
    expectThrows<std::logic_error>(
        [&] { manager.updateStatus(first.getId(), OrderStatus::Paid); }, "paid twice");
    check(manager.getTurnover() == rub(1600), "second payment adds nothing");
    expectThrows<std::logic_error>(
        [&] { manager.updateStatus(second.getId(), OrderStatus::Paid);
              manager.updateStatus(second.getId(), OrderStatus::Shipped); },
        "cannot ship without delivery");

    manager.updateStatus(first.getId(), OrderStatus::Cancelled);
    check(manager.getTurnover() == rub(800), "refund of cancelled order");
    check(manager.getActiveOrders("Vera") == 1, "cancel frees the limit");
}

void testOperatorsAndOrderCopy() {
    std::shared_ptr<Delivery> post = std::make_shared<PostDelivery>();
    Order order(1, "Dina", "Saint Petersburg");
    order.addItem(book(1, 2));

    *post << order;
    check(order.getDelivery() == post, "delivery << order");
    PercentDiscount percent(10);
    FreeDeliveryDiscount freeDelivery;
    order + percent + freeDelivery;
    check(order.getTotalPrice() == rub(1440), "order + discount + discount");

    std::ostringstream output;
    output << order;
    check(output.str().find("Order 1 | Dina | pending") == 0, "ostream << order");

    Order copy(order);
    copy.applyDiscount(PercentDiscount(50));
    check(order.getItemsPrice() == rub(1440), "original price unchanged");
    check(copy.getItemsPrice() == rub(720), "copy has own items");

    PostDelivery local;
    expectThrows<std::bad_weak_ptr>([&] { local << order; },
                                    "delivery must be owned by shared_ptr");
    order.setStatus(OrderStatus::Paid);
    expectThrows<std::logic_error>([&] { order + percent; }, "no discounts after payment");
}

// ---------- работа 3 ----------

void testReservationProtectsWarehouse() {
    Warehouse first(2);
    Warehouse second(2);
    first.addProduct(phone(1, 1000, 3));
    Product& product = *first.findById(1);
    product.reserve(2);
    check(product.getAvailable() == 1, "available = quantity - reserved");
    expectThrows<std::invalid_argument>([&] { product.reserve(2); }, "over reserve");
    expectThrows<std::invalid_argument>([&] { product.changeQuantity(-2); },
                                        "decrease below reserve");
    expectThrows<std::logic_error>([&] { first.removeById(1); }, "remove reserved");
    expectThrows<std::logic_error>([&] { product.transferTo(second); }, "transfer reserved");

    Warehouse copy(first);
    check(copy.findById(1)->getReserved().getValue() == 0, "copy has stock only");
    expectThrows<std::logic_error>([&] { first = second; }, "overwrite reserved warehouse");
    check(first.findById(1) == &product, "warehouse kept after refused copy");

    product.writeOffReserved(2);
    check(product.getQuantity().getValue() == 1, "write off decreases quantity");
    check(product.getReserved().getValue() == 0, "write off clears reserve");
    check(first.removeById(1), "remove after reserve is gone");
}

void testSecondOrderRejectedWithoutDamage() {
    ShopFacade shop(3, 3, 5);
    const int id = shop.addProduct("smartphone", "Phone", rub(1000), Quantity(3), Weight(0.2));
    const int order = shop.createOrder("Anna", "Moscow", {{id, 2}}, "courier", "none");
    expectThrows<std::invalid_argument>(
        [&] { shop.createOrder("Boris", "Moscow", {{id, 2}}, "courier", "none"); },
        "second order for 2 of 1 available");
    const Product& product = shop.getProduct(id);
    check(product.getReserved().getValue() == 2, "first reserve kept");
    check(product.getQuantity().getValue() == 3, "physical stock unchanged");
    check(shop.getManager().getOrders().size() == 1, "rejected order not registered");
    check(shop.getManager().findOrder(order)->getStatus() == OrderStatus::Pending,
          "creation does not pay");
    check(shop.getManager().getCustomerCount() == 1, "rejected customer not counted");
}

void testMultiLineOrderIsAtomic() {
    ShopFacade shop(3, 3, 1);
    const int first = shop.addProduct("laptop", "Laptop", rub(60000), Quantity(2), Weight(2));
    const int second = shop.addProduct("bread", "Bread", rub(50), Quantity(1), Weight(0.5));

    expectThrows<std::invalid_argument>(
        [&] { shop.createOrder("Vera", "Moscow", {{first, 1}, {second, 2}}, "post", "none"); },
        "second line is short");
    expectThrows<std::invalid_argument>(
        [&] { shop.createOrder("Vera", "Moscow", {{first, 1}, {99, 1}}, "post", "none"); },
        "second line is missing");
    expectThrows<std::invalid_argument>(
        [&] { shop.createOrder("Vera", "Vladivostok", {{first, 1}}, "post", "none"); },
        "delivery unavailable");
    check(shop.getProduct(first).getReserved().getValue() == 0, "no partial reserve");
    check(shop.getManager().getOrders().empty(), "no partial order");

    shop.createOrder("Vera", "Moscow", {{first, 1}, {first, 1}}, "post", "none");
    check(shop.getProduct(first).getReserved().getValue() == 2, "same product lines merged");
    expectThrows<std::overflow_error>(
        [&] { shop.createOrder("Vera", "Moscow", {{second, 1}}, "post", "none"); },
        "active order limit");
    check(shop.getProduct(second).getReserved().getValue() == 0, "limit error keeps stock");
    const int next = shop.createOrder("Egor", "Moscow", {{second, 1}}, "post", "none");
    check(next == 2, "order IDs are not wasted by rejected orders");
}

void testPriceSnapshotAndPaidAmount() {
    ShopFacade shop(3, 3, 5);
    const int id = shop.addProduct("smartphone", "Phone", rub(1000), Quantity(5), Weight(0.2));
    const int orderId = shop.createOrder("Anna", "Moscow", {{id, 2}}, "courier", "percent");
    const Order& order = *shop.getManager().findOrder(orderId);
    check(order.getTotalPrice() == rub(2300), "1800 after 10% + 500 courier");

    shop.setPrice(id, rub(1500));
    check(order.getTotalPrice() == rub(2300), "catalog price does not change order");
    shop.confirmPayment(orderId);
    check(order.getPaidAmount() == rub(2300), "paid amount fixed");
    shop.setPrice(id, rub(10));
    shop.setRegionServed("Moscow", false);
    check(order.getTotalPrice() == rub(2300), "paid amount survives catalog and settings");
    check(shop.getManager().getTurnover() == rub(2300), "turnover equals paid amount");
}

void testPaymentAndCancelHappenOnce() {
    ShopFacade shop(3, 3, 5);
    const int id = shop.addProduct("milk", "Milk", rub(90), Quantity(10), Weight(1));
    const int paid = shop.createOrder("Dina", "Moscow", {{id, 4}}, "pickup", "none");
    const int other = shop.createOrder("Dina", "Moscow", {{id, 3}}, "pickup", "none");

    shop.confirmPayment(paid);
    expectThrows<std::logic_error>([&] { shop.confirmPayment(paid); }, "repeat payment");
    check(shop.getManager().getTurnover() == rub(360), "turnover counted once");
    check(shop.getProduct(id).getAvailable() == 3, "payment does not change stock");

    shop.cancelOrder(other);
    check(shop.getProduct(id).getAvailable() == 6, "cancel returns 3");
    expectThrows<std::logic_error>([&] { shop.cancelOrder(other); }, "repeat cancel");
    check(shop.getProduct(id).getAvailable() == 6, "returned exactly once");

    shop.cancelOrder(paid);
    check(shop.getManager().getTurnover() == rub(0), "paid cancel is refunded");
    check(shop.getProduct(id).getAvailable() == 10, "everything is available again");
    check(shop.getManager().getActiveOrders("Dina") == 0, "limit freed once per order");
    expectThrows<std::invalid_argument>([&] { shop.cancelOrder(42); }, "missing order");
}

void testShipChecksDeliveryAndWritesOff() {
    ShopFacade shop(3, 3, 5);
    const int id = shop.addProduct("jacket", "Jacket", rub(4990), Quantity(5), Weight(0.9));
    const int orderId = shop.createOrder("Gleb", "Moscow", {{id, 2}}, "courier", "none");
    expectThrows<std::logic_error>([&] { shop.shipOrder(orderId); }, "ship before payment");
    shop.confirmPayment(orderId);

    shop.setRegionServed("Moscow", false);
    expectThrows<std::invalid_argument>([&] { shop.shipOrder(orderId); }, "region closed");
    const Order& order = *shop.getManager().findOrder(orderId);
    check(order.getStatus() == OrderStatus::Paid, "refused shipping keeps paid");
    check(shop.getProduct(id).getReserved().getValue() == 2, "refused shipping keeps reserve");

    shop.setRegionServed("Moscow", true);
    shop.shipOrder(orderId);
    check(order.getStatus() == OrderStatus::Shipped, "shipped");
    check(shop.getProduct(id).getQuantity().getValue() == 3, "stock written off");
    check(shop.getProduct(id).getReserved().getValue() == 0, "reserve cleared");
    expectThrows<std::logic_error>([&] { shop.cancelOrder(orderId); }, "cancel after ship");
    shop.confirmDelivery(orderId);
    check(shop.getManager().getActiveOrders("Gleb") == 0, "delivered frees limit");
}

void testInputParserConvertsAtBoundary() {
    Price price;
    check(parsePrice("1000.00", price) && price.getValue() == 100000, "1000.00 RUB");
    check(parsePrice("95.5", price) && price.getValue() == 9550, "95.5 RUB");
    check(parsePrice("7", price) && price.getValue() == 700, "7 RUB");
    for (const std::string bad : {"", "-1", "1.234", "1e3", "abc", "1.", ".5", "1,5"}) {
        check(!parsePrice(bad, price), "rejects price " + bad);
    }
    int value;
    check(parseInteger("-3", value) && value == -3, "signed delta");
    check(!parseInteger("99999999999", value), "int overflow");
    check(!parseInteger("2x", value), "trailing text");
    OrderLine line{0, 0};
    check(parseOrderLine("12:3", line) && line.productId == 12 && line.quantity == 3,
          "order line");
    check(!parseOrderLine("12:0", line) && !parseOrderLine("12", line), "bad order line");
    const std::vector<std::string> tokens = tokenize("add product x \"Учебный телефон\" 1");
    check(tokens.size() == 5 && tokens[3] == "Учебный телефон", "quoted token");
    expectThrows<CommandSyntaxError>([] { tokenize("create order \"Anna"); }, "open quote");
}

void testChainCreatesCommandsAndSeparatesErrors() {
    std::unique_ptr<CommandHandler> chain = makeCommandChain();
    check(dynamic_cast<AddProductCommand*>(
              chain->handle(tokenize("add product milk Milk 89.90 3 1")).get()) != nullptr,
          "product handler");
    check(dynamic_cast<ShipOrderCommand*>(chain->handle(tokenize("ship order 1")).get()) !=
              nullptr,
          "order handler");
    check(dynamic_cast<ShowStatisticsCommand*>(
              chain->handle(tokenize("show statistics")).get()) != nullptr,
          "info handler after two others");
    expectThrows<UnknownCommandError>([&] { chain->handle(tokenize("buy milk")); },
                                      "unknown command");
    expectThrows<UnknownCommandError>([&] { chain->handle(tokenize("show money")); },
                                      "unknown show target");
    expectThrows<CommandSyntaxError>([&] { chain->handle(tokenize("ship order")); },
                                     "missing argument");
    expectThrows<CommandSyntaxError>([&] { chain->handle(tokenize("set price 1 -5")); },
                                     "bad price");
    expectThrows<CommandSyntaxError>(
        [&] { chain->handle(tokenize("create order A B 1:2")); }, "missing delivery");

    ShopFacade shop(3, 3, 5);
    executeLine(shop, *chain, "add product milk Milk 89.90 3 1");
    const std::string unknown = executeLine(shop, *chain, "sell product 1");
    const std::string syntax = executeLine(shop, *chain, "change stock 1 many");
    const std::string domain = executeLine(shop, *chain, "change stock 1 -9");
    check(unknown.find("Unknown command") == 0, "unknown text");
    check(syntax.find("Invalid arguments") == 0, "syntax text");
    check(domain.find("Error:") == 0, "domain text");
    check(shop.getProduct(1).getQuantity().getValue() == 3, "failed input changes nothing");
    check(executeLine(shop, *chain, "create order \"A\" \"Moscow\" 1:2 pickup gift")
                  .find("Created order 1") == 0,
          "order through full path");
    check(shop.getProduct(1).getAvailable() == 1, "gift is not taken from stock");
    check(executeLine(shop, *chain, "help").find("create order") != std::string::npos,
          "help lists real grammar");
}

// ---------- работа 4 ----------

LogEvent fixedEvent(const std::string& source, const std::string& message) {
    return LogEvent("2025-04-07T14:23:01", LogLevel::Info, source, message);
}

std::vector<std::string> lines(const std::string& text) {
    std::vector<std::string> result;
    std::istringstream input(text);
    std::string line;
    while (std::getline(input, line)) {
        result.push_back(line);
    }
    return result;
}

std::size_t countContaining(const std::string& text, const std::string& part) {
    std::size_t count = 0;
    for (const std::string& line : lines(text)) {
        if (line.find(part) != std::string::npos) {
            ++count;
        }
    }
    return count;
}

std::string readFile(const std::string& path) {
    std::ifstream input(path);
    std::ostringstream content;
    content << input.rdbuf();
    return content.str();
}

// считает вызовы format: проверка что null не форматирует и прокси форматирует один раз
class CountingFormatter : public ILogFormatter {
public:
    explicit CountingFormatter(int& calls) : calls_(calls) {}
    std::string format(const LogEvent& event) const override {
        ++calls_;
        return "#" + event.message;
    }
    std::string getName() const override { return "counting"; }

private:
    int& calls_;
};

// журнал магазина в строковый поток, формат текст
std::shared_ptr<LoggingProxy> journalTo(std::ostream& output) {
    return std::make_shared<LoggingProxy>(std::make_unique<ConsoleLogger>(output),
                                          std::make_unique<TextFormatter>());
}

void testFormattersProduceThreeFormats() {
    const LogEvent event = fixedEvent("USER", "add product Smartphone");
    const std::string text = TextFormatter().format(event);
    const std::string json = JsonFormatter().format(event);
    const std::string csv = CsvFormatter().format(event);
    check(text == "[2025-04-07 14:23:01] [INFO] [USER] add product Smartphone", "text: " + text);
    check(json == "{\"timestamp\":\"2025-04-07T14:23:01\",\"level\":\"INFO\","
                  "\"source\":\"USER\",\"message\":\"add product Smartphone\"}",
          "json: " + json);
    check(csv == "2025-04-07 14:23:01;INFO;USER;add product Smartphone", "csv: " + csv);

    const LogEvent special("2025-04-07T14:23:01", LogLevel::Error, "US\"ER",
                           "a \"q\" \\ b\nc\td;e\x01 Молоко");
    const std::string escaped = JsonFormatter().format(special);
    check(escaped.find("\"source\":\"US\\\"ER\"") != std::string::npos, "json source escape");
    check(escaped.find("a \\\"q\\\" \\\\ b\\nc\\td;e\\u0001 Молоко") != std::string::npos,
          "json message escape: " + escaped);
    check(escaped.find('\n') == std::string::npos, "json is one line");
    const std::string flat = CsvFormatter().format(special);
    check(flat == "2025-04-07 14:23:01;ERROR;US\"ER;a \"q\" \\ b c\td e\x01 Молоко",
          "csv replaces ; and newlines: " + flat);
    check(lines(flat).size() == 1 && countContaining(flat, ";") == 1, "csv one line");
    std::size_t separators = 0;
    for (char symbol : flat) {
        separators += symbol == ';' ? 1 : 0;
    }
    check(separators == 3, "csv keeps exactly 3 separators");
    check(lines(TextFormatter().format(special)).size() == 1, "text one line");

    LogLevel level = LogLevel::Info;
    check(parseLogLevel("alert", level) && level == LogLevel::Alert, "parse level");
    check(!parseLogLevel("debug", level) && level == LogLevel::Alert, "bad level untouched");
    const std::string now = LogEvent::getCurrentTimestamp();
    check(now.size() == 19 && now[4] == '-' && now[10] == 'T' && now[13] == ':',
          "ISO timestamp " + now);
}

void testFormatterFactory() {
    check(createFormatter("text")->getName() == "text", "text");
    check(createFormatter("JSON")->getName() == "json", "json any case");
    check(createFormatter("Csv")->getName() == "csv", "csv");
    expectThrows<std::invalid_argument>([] { createFormatter("xml"); }, "unknown format");
}

void testNullLoggerAndProxySkipFormatting() {
    int calls = 0;
    NullLogger null;
    null.log(fixedEvent("USER", "x"));
    null.write("x");
    check(!null.isEnabled(), "null is disabled");
    LoggingProxy proxy(std::make_unique<NullLogger>(),
                       std::make_unique<CountingFormatter>(calls));
    proxy.log(fixedEvent("USER", "x"));
    check(calls == 0, "proxy does not format for null logger");
    std::ostringstream output;
    proxy.setLogger(std::make_unique<ConsoleLogger>(output));
    proxy.log(fixedEvent("USER", "x"));
    check(calls == 1 && output.str() == "#x\n", "formatted once after enabling");
}

void testProxySwitchesLoggerAndFormatAtRuntime() {
    std::ostringstream first;
    std::ostringstream second;
    LoggingProxy proxy(std::make_unique<ConsoleLogger>(first),
                       std::make_unique<CsvFormatter>());
    proxy.log(fixedEvent("WAREHOUSE", "stock"));
    proxy.setFormatterFromString("text");
    proxy.log(fixedEvent("WAREHOUSE", "stock"));
    proxy.setLogger(std::make_unique<ConsoleLogger>(second));
    proxy.setFormatter(std::make_unique<JsonFormatter>());
    proxy.log(fixedEvent("WAREHOUSE", "stock"));
    const std::vector<std::string> a = lines(first.str());
    check(a.size() == 2 && a[0] == "2025-04-07 14:23:01;INFO;WAREHOUSE;stock" &&
              a[1] == "[2025-04-07 14:23:01] [INFO] [WAREHOUSE] stock",
          "csv then text into first stream: " + first.str());
    check(lines(second.str()).size() == 1 && second.str().find("{\"timestamp\"") == 0,
          "json into second stream");
    proxy.setLoggerFromString("null");
    check(proxy.getLoggerName() == "null" && !proxy.isEnabled(), "null by name");
    expectThrows<std::invalid_argument>([&] { proxy.setLoggerFromString("printer"); },
                                        "unknown logger");
    expectThrows<std::invalid_argument>([&] { proxy.setLoggerFromString("file"); },
                                        "file needs name");
    expectThrows<std::invalid_argument>([&] { proxy.setLoggerFromString("null", "x"); },
                                        "null has no argument");
    expectThrows<std::invalid_argument>([&] { proxy.setLogger(nullptr); }, "null pointer");
    check(proxy.getLoggerName() == "null" && proxy.getFormatterName() == "json",
          "failed switches keep previous state");
}

void testNestedProxyWritesOneRecord() {
    std::ostringstream output;
    auto inner = std::make_unique<LoggingProxy>(std::make_unique<ConsoleLogger>(output),
                                                std::make_unique<TextFormatter>());
    LoggingProxy outer(std::move(inner), std::make_unique<JsonFormatter>());
    outer.log(fixedEvent("ORDER", "Order #1 created"));
    check(lines(output.str()).size() == 1, "one record for one event");
    check(output.str().find("{\"timestamp\"") == 0, "outer format wins, inner does not reformat");
}

void testFileLoggerRaiiClosesOnScopeAndException() {
    static_assert(!std::is_copy_constructible<FileLogger>::value, "FileLogger is not copyable");
    static_assert(!std::is_copy_assignable<FileLogger>::value, "FileLogger is not assignable");
    static_assert(!std::is_copy_constructible<LoggingProxy>::value, "proxy is not copyable");
    const std::string path = "lab4-test-raii.log";
    std::remove(path.c_str());
    const int before = FileLogger::getOpenFileCount();
    {
        FileLogger logger(path, FileMode::Truncate, std::make_unique<CsvFormatter>());
        check(FileLogger::getOpenFileCount() == before + 1, "opened in constructor");
        logger.log(fixedEvent("USER", "first"));
    }
    check(FileLogger::getOpenFileCount() == before, "closed at end of scope");
    try {
        FileLogger logger(path);
        logger.write("second");
        throw std::runtime_error("business failure");
    } catch (const std::runtime_error&) {
    }
    check(FileLogger::getOpenFileCount() == before, "closed during stack unwinding");
    check(readFile(path) == "2025-04-07 14:23:01;INFO;USER;first\nsecond\n",
          "append mode keeps earlier lines: " + readFile(path));
    expectThrows<LogFileError>([] { FileLogger("lab4-no-dir/sub/x.log"); }, "open failure");
    check(FileLogger::getOpenFileCount() == before, "failed open leaves nothing open");
    std::remove(path.c_str());
}

void testProxyClosesOldFileAndKeepsLoggerOnOpenError() {
    const std::string path = "lab4-test-proxy.log";
    std::remove(path.c_str());
    const int before = FileLogger::getOpenFileCount();
    LoggingProxy proxy(std::make_unique<NullLogger>(), std::make_unique<JsonFormatter>());
    proxy.setLoggerFromString("file", path);
    check(FileLogger::getOpenFileCount() == before + 1, "file opened by proxy");
    proxy.log(fixedEvent("PRICE", "Laptop: 999.99 -> 850.00"));
    expectThrows<LogFileError>(
        [&] { proxy.setLoggerFromString("file", "lab4-no-dir/sub/x.log"); }, "bad path");
    check(proxy.getLoggerName() == "file " + path, "old file logger stays after error");
    proxy.log(fixedEvent("PRICE", "second"));
    proxy.setLoggerFromString("null");
    check(FileLogger::getOpenFileCount() == before, "old file closed on switch");
    const std::vector<std::string> written = lines(readFile(path));
    check(written.size() == 2 && written[0].find("\"source\":\"PRICE\"") != std::string::npos,
          "both records in file");
    std::remove(path.c_str());
}

void testWriteErrorDoesNotBreakShop() {
    std::ostringstream broken;
    broken.setstate(std::ios::badbit);
    ConsoleLogger direct(broken);
    expectThrows<LogWriteError>([&] { direct.write("x"); }, "direct write reports error");

    auto proxy = std::make_shared<LoggingProxy>(std::make_unique<ConsoleLogger>(broken),
                                                std::make_unique<TextFormatter>());
    ShopFacade shop(3, 3, 3, proxy);
    const std::string result = shop.processInput("add product milk Milk 89.90 3 1");
    check(result.find("Added product 1") == 0, "operation succeeds when log fails");
    check(shop.getProduct(1).getQuantity().getValue() == 3, "state changed once");
    check(proxy->getFailedWrites() == 2 && !proxy->getLastError().empty(),
          "USER and WAREHOUSE write failures counted");
}

void testShopLogsAllCategoriesOnce() {
    std::ostringstream output;
    ShopFacade shop(5, 3, 1, journalTo(output));
    shop.processInput("add product milk Milk 89.90 3 1");
    shop.processInput("change stock 1 7");
    shop.processInput("set price 1 95");
    shop.processInput("create order \"Анна\" \"Moscow\" 1:4 courier");
    shop.processInput("create order \"Борис\" \"Moscow\" 1:20 courier");
    shop.processInput("create order \"Анна\" \"Moscow\" 1:1 courier");
    shop.processInput("confirm payment 1");
    shop.processInput("close region Moscow");
    shop.processInput("ship order 1");
    shop.processInput("open region Moscow");
    shop.processInput("ship order 1");
    shop.processInput("add product bread Bread 50 4 0.5");
    shop.processInput("transfer product 2");
    shop.processInput("remove product 1");
    shop.processInput("change stock 1 -2");
    shop.processInput("show warehouse");
    const std::string log = output.str();
    for (const char* source : {"[USER]", "[WAREHOUSE]", "[PRICE]", "[ORDER]", "[ERROR]"}) {
        check(log.find(source) != std::string::npos, std::string("category ") + source);
    }
    check(countContaining(log, "[USER]") == 16, "every command logged once as USER");
    check(countContaining(log, "old=89.90 new=95.00 (user: admin)") == 1, "price old and new");
    check(countContaining(log, "Order #1 created") == 1, "created once");
    check(countContaining(log, "pending -> paid") == 1, "paid once");
    check(countContaining(log, "shipped via Courier") == 1, "shipped once");
    check(countContaining(log, "Not enough product 1") == 1, "insufficient stock error");
    check(countContaining(log, "Active order limit reached") == 1, "limit error");
    check(countContaining(log, "Delivery Courier is not available") == 1, "delivery error");
    check(countContaining(log, "received 7 units of Milk, stock=10") == 1, "receive");
    check(countContaining(log, "shipped 4 units of Milk for order #1") == 1, "shipment");
    check(countContaining(log, "moved 4 units of Bread to Secondary") == 1, "move");
    check(countContaining(log, "written off 6 units of Milk, product 1 removed") == 1,
          "write off by removal");
    check(countContaining(log, "[ERROR] [ERROR] change stock: Product 1 not found") == 1,
          "error after removal");
    check(countContaining(log, "Warehouse Main: 0/5 positions | Stock: empty") == 1,
          "warehouse operator<< in log");
    check(log.find("[ERROR] [ERROR]") != std::string::npos, "level and source ERROR");
}

void testLoggingCommandsThroughChain() {
    std::ostringstream output;
    ShopFacade shop(5, 3, 3, journalTo(output));
    check(shop.processInput("set_format csv") == "Log format: csv.", "set_format");
    shop.processInput("add product milk Milk 89.90 3 1");
    check(shop.processInput("set_logger null") == "Logger: null.", "set_logger null");
    shop.processInput("change stock 1 2");
    check(shop.getProduct(1).getQuantity().getValue() == 5, "null logger keeps operations");
    const std::size_t beforeNull = lines(output.str()).size();
    check(beforeNull == 2, "nothing logged while null, logging commands not logged");
    check(lines(output.str())[0].find(";INFO;USER;add product milk") != std::string::npos,
          "csv line in shop");
    check(shop.processInput("set_format xml").find("Invalid arguments") == 0, "bad format");
    check(shop.processInput("set_logger file").find("Invalid arguments") == 0, "no file name");
    check(shop.processInput("set_logger console extra").find("Invalid arguments") == 0,
          "console has no args");
    check(shop.getLogger().getFormatterName() == "csv", "format unchanged after errors");
    check(dynamic_cast<SetLoggerCommand*>(
              makeCommandChain()->handle(tokenize("set_logger file \"a b.log\"")).get()) !=
              nullptr,
          "quoted file name");
    check(shop.processInput("status").find("Turnover") == 0, "status alias");
    check(shop.processInput("change price 1 10").find("Catalog price") == 0, "change price");
    check(shop.processInput("show warehouse") ==
              "Warehouse Main: 1/5 positions | Stock: Milk=5",
          "show warehouse text");
    check(shop.processInput("show settings").find("Logging: null, format csv") !=
              std::string::npos,
          "settings show logging");
}

void testOutputOperatorsForKeyClasses() {
    Warehouse warehouse(3, "Main");
    warehouse.addProduct(phone(1, 1000, 2));
    std::ostringstream productText;
    productText << *warehouse.findById(1);
    check(productText.str() == warehouse.findById(1)->getInfo(), "product operator<<");
    check(toLogString(warehouse) == "Warehouse Main: 1/3 positions | Stock: Phone=2",
          "warehouse operator<< " + toLogString(warehouse));
    warehouse.findById(1)->reserve(1);
    check(warehouse.getStockSummary() == "Phone=2 (reserved 1)", "reserve in summary");
    Order order(7, "Анна", "Moscow");
    order.addItem(book(1, 2));
    check(toLogString(order).find("Order 7 | Анна | pending | items=1") == 0,
          "order operator<< " + toLogString(order));
    check(toLogString(Warehouse(2)) == "Warehouse: 0/2 positions | Stock: empty",
          "unnamed warehouse");
}

void testWarehouseAssignmentKeepsIdentityAndIndependence() {
    std::ostringstream output;
    auto journal = journalTo(output);
    Warehouse main(3, "Main");
    Warehouse second(3, "Secondary");
    main.setLogger(journal);
    second.setLogger(journal);
    main.addProduct(phone(1, 1000, 2));
    second = main;
    check(second.getName() == "Secondary", "assignment keeps target name");
    check(countContaining(output.str(), "warehouse Secondary: replaced by copy of Main") == 1,
          "assignment logged by target");
    second.findById(1)->changeQuantity(5);
    second.findById(1)->setPrice(rub(1));
    check(main.findById(1)->getQuantity().getValue() == 2 &&
              main.findById(1)->getPrice() == rub(1000),
          "deep copy: source unchanged after changing copy");
    Warehouse copy(main);
    check(copy.getName() == "Main", "copy constructor copies name");
    copy.findById(1)->changeQuantity(1);
    check(main.findById(1)->getQuantity().getValue() == 2, "copy is independent");
    // общий журнал разделяется, а не копируется: shared_ptr указывает на один прокси
    check(journal.use_count() == 4, "main, second and copy share one journal");
}

void testPriceManagerAndErrorHandler() {
    std::ostringstream output;
    auto journal = journalTo(output);
    std::unique_ptr<Product> laptop = LaptopFactory().createProduct(
        1, "Laptop", Price::fromRubles(999, 99), Quantity(1), Weight(1.7));
    PriceManager prices(journal);
    prices.changePrice(*laptop, rub(850), "admin");
    check(laptop->getPrice() == rub(850), "price changed");
    ErrorHandler errors(journal);
    errors.reportError("ship order", "delivery region not supported");
    errors.reportError("", "disk almost full", LogLevel::Alert);
    const std::vector<std::string> written = lines(output.str());
    check(written.size() == 3, "three records");
    check(written[0].find("[PRICE] price change: Laptop (id 1) old=999.99 new=850.00 "
                          "(user: admin)") != std::string::npos,
          written[0]);
    check(written[1].find("[ERROR] [ERROR] ship order: delivery region not supported") !=
              std::string::npos,
          written[1]);
    check(written[2].find("[ALERT] [ERROR] disk almost full") != std::string::npos, written[2]);
    PriceManager silent;
    silent.changePrice(*laptop, rub(800), "admin");
    check(laptop->getPrice() == rub(800), "works without journal");
}

int main() {
    const std::vector<std::pair<std::string, void (*)()>> tests = {
        {"testValueClassesValidateAndChangeValues", testValueClassesValidateAndChangeValues},
        {"testAllFactoriesCreateTheCorrectProduct", testAllFactoriesCreateTheCorrectProduct},
        {"testWarehouseValidatesCapacityAndNullProducts",
         testWarehouseValidatesCapacityAndNullProducts},
        {"testWarehouseRuleOfFiveKeepsDeepCopiesIndependent",
         testWarehouseRuleOfFiveKeepsDeepCopiesIndependent},
        {"testIteratorsTraverseMutableAndConstWarehouses",
         testIteratorsTraverseMutableAndConstWarehouses},
        {"testFlyweightSharesProductTypes", testFlyweightSharesProductTypes},
        {"testDeliveryStrategiesAndProxy", testDeliveryStrategiesAndProxy},
        {"testDiscountStrategies", testDiscountStrategies},
        {"testObserverUpdatesManager", testObserverUpdatesManager},
        {"testOperatorsAndOrderCopy", testOperatorsAndOrderCopy},
        {"testReservationProtectsWarehouse", testReservationProtectsWarehouse},
        {"testSecondOrderRejectedWithoutDamage", testSecondOrderRejectedWithoutDamage},
        {"testMultiLineOrderIsAtomic", testMultiLineOrderIsAtomic},
        {"testPriceSnapshotAndPaidAmount", testPriceSnapshotAndPaidAmount},
        {"testPaymentAndCancelHappenOnce", testPaymentAndCancelHappenOnce},
        {"testShipChecksDeliveryAndWritesOff", testShipChecksDeliveryAndWritesOff},
        {"testInputParserConvertsAtBoundary", testInputParserConvertsAtBoundary},
        {"testChainCreatesCommandsAndSeparatesErrors",
         testChainCreatesCommandsAndSeparatesErrors},
        {"testFormattersProduceThreeFormats", testFormattersProduceThreeFormats},
        {"testFormatterFactory", testFormatterFactory},
        {"testNullLoggerAndProxySkipFormatting", testNullLoggerAndProxySkipFormatting},
        {"testProxySwitchesLoggerAndFormatAtRuntime", testProxySwitchesLoggerAndFormatAtRuntime},
        {"testNestedProxyWritesOneRecord", testNestedProxyWritesOneRecord},
        {"testFileLoggerRaiiClosesOnScopeAndException", testFileLoggerRaiiClosesOnScopeAndException},
        {"testProxyClosesOldFileAndKeepsLoggerOnOpenError", testProxyClosesOldFileAndKeepsLoggerOnOpenError},
        {"testWriteErrorDoesNotBreakShop", testWriteErrorDoesNotBreakShop},
        {"testShopLogsAllCategoriesOnce", testShopLogsAllCategoriesOnce},
        {"testLoggingCommandsThroughChain", testLoggingCommandsThroughChain},
        {"testOutputOperatorsForKeyClasses", testOutputOperatorsForKeyClasses},
        {"testWarehouseAssignmentKeepsIdentityAndIndependence", testWarehouseAssignmentKeepsIdentityAndIndependence},
        {"testPriceManagerAndErrorHandler", testPriceManagerAndErrorHandler},
    };

    int failures = 0;
    for (const auto& test : tests) {
        try {
            test.second();
            std::cout << "[PASS] " << test.first << '\n';
        } catch (const std::exception& error) {
            ++failures;
            std::cerr << "[FAIL] " << test.first << ": " << error.what() << '\n';
        }
    }

    std::cout << (static_cast<int>(tests.size()) - failures) << '/'
              << tests.size() << " tests passed\n";
    return failures == 0 ? 0 : 1;
}
