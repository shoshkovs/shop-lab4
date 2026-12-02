#pragma once

#include "ILogger.h"
#include "IObserver.h"
#include "Order.h"
#include "OrderItem.h"
#include "Price.h"

#include <cstddef>
#include <memory>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

class OrderManager : public IObserver {
public:
    explicit OrderManager(int maxActiveOrders);
    // менеджер подписан на заказы по адресу, копия или перенос сломали бы подписку
    OrderManager(const OrderManager& other) = delete;
    OrderManager& operator=(const OrderManager& other) = delete;
    OrderManager(OrderManager&& other) = delete;
    OrderManager& operator=(OrderManager&& other) = delete;
    ~OrderManager() override = default;

    Order& createOrder(const std::string& customer,
                       const std::vector<std::shared_ptr<OrderItem>>& items,
                       const std::string& region = "Saint Petersburg");
    // заказ собирается отдельно и попадает в менеджер только целиком
    std::unique_ptr<Order> prepareOrder(const std::string& customer,
                                        const std::string& region) const;
    Order& registerOrder(std::unique_ptr<Order> order);
    void updateStatus(int orderId, OrderStatus newStatus);
    Order* findOrder(int orderId);
    const Order* findOrder(int orderId) const;
    const std::vector<std::unique_ptr<Order>>& getOrders() const;

    const Price& getTurnover() const;
    int getMaxActiveOrders() const;
    std::size_t getCustomerCount() const;
    int getActiveOrders(const std::string& customer) const;

    void onOrderEvent(const OrderEvent& event) override;
    // журнал изменений заказов: создание, оплата, отправка, доставка, отмена
    void setLogger(std::shared_ptr<ILogger> logger);

private:
    std::vector<std::unique_ptr<Order>> orders_;
    std::set<std::string> customers_;
    std::unordered_map<std::string, int> activeOrders_;
    std::unordered_map<int, Price> paidAmounts_;
    Price turnover_;
    int maxActiveOrders_;
    int nextOrderId_;
    std::shared_ptr<ILogger> logger_;
};
