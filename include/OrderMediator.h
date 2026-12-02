#pragma once

#include "Delivery.h"
#include "Discount.h"
#include "Order.h"
#include "OrderManager.h"
#include "Warehouse.h"

#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

struct OrderLine {
    int productId;
    int quantity;
};

// посредник: только он знает склад, менеджер заказов и доставку
class OrderMediator {
public:
    OrderMediator(Warehouse& warehouse, OrderManager& manager);
    OrderMediator(const OrderMediator& other) = delete;
    OrderMediator& operator=(const OrderMediator& other) = delete;

    Order& placeOrder(const std::string& customer,
                      const std::string& region,
                      const std::vector<OrderLine>& lines,
                      const std::shared_ptr<Delivery>& delivery,
                      const Discount* discount);
    void confirmPayment(int orderId);
    void shipOrder(int orderId);
    void confirmDelivery(int orderId);
    void cancelOrder(int orderId);

    const std::vector<OrderLine>* findReservation(int orderId) const;
    int getReservedUnits() const;

private:
    Order& requireOrder(int orderId);
    std::map<int, int> mergeLines(const std::vector<OrderLine>& lines) const;
    Product& requireProduct(int productId);
    void requireReserve(const std::vector<OrderLine>& lines);

    Warehouse& warehouse_;
    OrderManager& manager_;
    std::unordered_map<int, std::vector<OrderLine>> reservations_;
};
