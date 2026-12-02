#pragma once

#include "Delivery.h"
#include "DeliveryProxy.h"
#include "Discount.h"
#include "ErrorHandler.h"
#include "LoggingProxy.h"
#include "OrderManager.h"
#include "OrderMediator.h"
#include "PriceManager.h"
#include "ProductFactory.h"
#include "Warehouse.h"

#include <map>
#include <memory>
#include <string>
#include <vector>

class Command;
class CommandHandler;

// фасад: единый вход для команд, сам ничего не считает, только делегирует
class ShopFacade {
public:
    // журнал по умолчанию: консоль и текстовый формат
    ShopFacade(int mainCapacity, int secondCapacity, int maxActiveOrders);
    // журнал передается как зависимость, фасад делит его с подсистемами
    ShopFacade(int mainCapacity, int secondCapacity, int maxActiveOrders,
               std::shared_ptr<LoggingProxy> logger);
    ShopFacade(const ShopFacade& other) = delete;
    ShopFacade& operator=(const ShopFacade& other) = delete;
    ~ShopFacade();

    // строка пользователя: журнал USER, разбор цепочкой, выполнение, ошибки текстом
    std::string processInput(const std::string& line);
    std::string processInput(const CommandHandler& chain, const std::string& line);
    // ошибка выполнения пишется в журнал ERROR и пробрасывается дальше
    std::string execute(const Command& command);

    // управление журналом, вызывается командами set_logger и set_format
    void setLogger(const std::string& type, const std::string& argument);
    void setLogFormat(const std::string& type);
    LoggingProxy& getLogger();
    const LoggingProxy& getLogger() const;
    // показать активный склад и записать остатки в журнал
    std::string describeWarehouse() const;

    // товары, ID выдает фасад и передает фабрике
    int addProduct(const std::string& type, const std::string& name,
                   const Price& price, const Quantity& quantity, const Weight& weight);
    void removeProduct(int productId);
    void setPrice(int productId, const Price& price);
    void changeStock(int productId, int delta);
    void transferProduct(int productId);
    void useWarehouse(int number);
    void copyWarehouse();
    const Warehouse& getActiveWarehouse() const;
    int getActiveNumber() const;
    const Product& getProduct(int productId) const;

    // заказы, вся координация в посреднике
    int createOrder(const std::string& customer, const std::string& region,
                    const std::vector<OrderLine>& lines,
                    const std::string& delivery, const std::string& discount);
    void confirmPayment(int orderId);
    void shipOrder(int orderId);
    void confirmDelivery(int orderId);
    void cancelOrder(int orderId);
    const OrderManager& getManager() const;
    const OrderMediator& getMediator() const;

    // настройки
    void setRegionServed(const std::string& region, bool served);
    std::vector<std::string> getProductTypes() const;
    std::vector<std::string> getDeliveryNames() const;
    std::vector<std::string> getDiscountNames() const;
    const std::vector<std::string>& getServedRegions() const;
    const Warehouse& getWarehouse(int number) const;

private:
    Warehouse& active();
    Warehouse& other();
    Product& requireProduct(int productId);

    // журнал объявлен первым: подсистемы получают его в конструкторе
    std::shared_ptr<LoggingProxy> logger_;
    PriceManager priceManager_;
    ErrorHandler errorHandler_;
    std::string operatorName_;
    std::unique_ptr<CommandHandler> chain_;
    Warehouse main_;
    Warehouse second_;
    int activeNumber_;
    OrderManager manager_;
    OrderMediator mediator_;
    std::map<std::string, std::unique_ptr<ProductFactory>> factories_;
    std::shared_ptr<DeliveryProxy> courier_;
    std::shared_ptr<DeliveryProxy> post_;
    std::map<std::string, std::shared_ptr<Delivery>> deliveries_;
    std::map<std::string, std::unique_ptr<Discount>> discounts_;
    int nextProductId_;
};
