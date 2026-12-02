#include "OrderManager.h"

#include "Delivery.h"
#include "Operators.h"
#include "TraceLog.h"

#include <stdexcept>

OrderManager::OrderManager(int maxActiveOrders)
    : turnover_(0), maxActiveOrders_(maxActiveOrders), nextOrderId_(1) {
    if (maxActiveOrders <= 0) {
        throw std::invalid_argument("Active order limit must be positive");
    }
}

Order& OrderManager::createOrder(const std::string& customer,
                                 const std::vector<std::shared_ptr<OrderItem>>& items,
                                 const std::string& region) {
    std::unique_ptr<Order> order = prepareOrder(customer, region);
    for (const std::shared_ptr<OrderItem>& item : items) {
        order->addItem(item);
    }
    return registerOrder(std::move(order));
}

std::unique_ptr<Order> OrderManager::prepareOrder(const std::string& customer,
                                                  const std::string& region) const {
    if (getActiveOrders(customer) >= maxActiveOrders_) {
        TraceLog::log("MANAGER", "create order", "limit for " + customer);
        throw std::overflow_error("Active order limit reached for " + customer);
    }
    return std::make_unique<Order>(nextOrderId_, customer, region);
}

Order& OrderManager::registerOrder(std::unique_ptr<Order> order) {
    if (order == nullptr || order->getId() != nextOrderId_ ||
        order->getStatus() != OrderStatus::Pending) {
        throw std::logic_error("Order was not prepared by this manager");
    }
    if (getActiveOrders(order->getCustomer()) >= maxActiveOrders_) {
        throw std::overflow_error("Active order limit reached for " +
                                  order->getCustomer());
    }
    // место в векторе резервируем заранее, чтобы после подписки ничего не бросало
    orders_.reserve(orders_.size() + 1);
    order->subscribe(this);
    int& active = activeOrders_[order->getCustomer()];
    customers_.insert(order->getCustomer());
    ++active;
    ++nextOrderId_;
    TraceLog::log("MANAGER", "create order",
                      std::to_string(order->getId()) + " for " + order->getCustomer());
    orders_.push_back(std::move(order));
    const Order& created = *orders_.back();
    // строка через operator<< заказа строится только при включенном журнале
    if (isLogging(logger_)) {
        logTo(logger_, LogLevel::Info, LogSource::Order,
              "Order #" + std::to_string(created.getId()) + " created, status " +
                  toString(created.getStatus()) + " | " + toLogString(created));
    }
    return *orders_.back();
}

void OrderManager::updateStatus(int orderId, OrderStatus newStatus) {
    Order* order = findOrder(orderId);
    if (order == nullptr) {
        throw std::out_of_range("Order not found");
    }
    // остальное сделает onOrderEvent после уведомления
    order->setStatus(newStatus);
}

Order* OrderManager::findOrder(int orderId) {
    for (const std::unique_ptr<Order>& order : orders_) {
        if (order->getId() == orderId) {
            return order.get();
        }
    }
    return nullptr;
}

const Order* OrderManager::findOrder(int orderId) const {
    for (const std::unique_ptr<Order>& order : orders_) {
        if (order->getId() == orderId) {
            return order.get();
        }
    }
    return nullptr;
}

const std::vector<std::unique_ptr<Order>>& OrderManager::getOrders() const {
    return orders_;
}

const Price& OrderManager::getTurnover() const {
    return turnover_;
}

int OrderManager::getMaxActiveOrders() const {
    return maxActiveOrders_;
}

std::size_t OrderManager::getCustomerCount() const {
    return customers_.size();
}

int OrderManager::getActiveOrders(const std::string& customer) const {
    auto found = activeOrders_.find(customer);
    return found == activeOrders_.end() ? 0 : found->second;
}

void OrderManager::onOrderEvent(const OrderEvent& event) {
    Order* order = findOrder(event.getOrderId());
    if (order == nullptr) {
        return;
    }
    const std::string& customer = order->getCustomer();

    if (event.getNewStatus() == OrderStatus::Paid) {
        // сумма уже зафиксирована заказом при оплате
        const Price& amount = order->getPaidAmount();
        paidAmounts_.insert_or_assign(order->getId(), amount);
        turnover_ = turnover_ + amount;
    }

    if (event.getNewStatus() == OrderStatus::Cancelled) {
        // если заказ уже оплатили, деньги возвращаются и оборот уменьшается
        auto paid = paidAmounts_.find(order->getId());
        if (paid != paidAmounts_.end()) {
            turnover_ = turnover_ - paid->second;
            paidAmounts_.erase(paid);
        }
    }

    if (event.getNewStatus() == OrderStatus::Cancelled ||
        event.getNewStatus() == OrderStatus::Delivered) {
        if (activeOrders_[customer] <= 0) {
            throw std::logic_error("Active order counter is broken");
        }
        --activeOrders_[customer];
    }

    if (isLogging(logger_)) {
        const std::string id = "order #" + std::to_string(order->getId());
        const std::string change =
            toString(event.getOldStatus()) + " -> " + toString(event.getNewStatus());
        std::string message;
        switch (event.getNewStatus()) {
            case OrderStatus::Paid:
                message = id + ": status changed " + change + ", paid " +
                          order->getPaidAmount().toString();
                break;
            case OrderStatus::Shipped:
                message = id + ": status changed " + change + ", shipped via " +
                          (order->getDelivery() != nullptr ? order->getDelivery()->getName()
                                                           : std::string("-"));
                break;
            case OrderStatus::Cancelled:
                message = id + ": cancelled (" + change + ")" +
                          (order->isPaid() ? ", refund " + order->getPaidAmount().toString()
                                           : std::string(", nothing to refund"));
                break;
            default:
                message = id + ": status changed " + change;
        }
        logTo(logger_, LogLevel::Info, LogSource::Order, message);
    }

    TraceLog::log("MANAGER", "order " + std::to_string(order->getId()),
                      toString(event.getOldStatus()) + " -> " +
                          toString(event.getNewStatus()) +
                          ", turnover " + turnover_.toString() +
                          ", active " + std::to_string(activeOrders_[customer]));
}

void OrderManager::setLogger(std::shared_ptr<ILogger> logger) {
    logger_ = std::move(logger);
}
