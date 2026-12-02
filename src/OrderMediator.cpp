#include "OrderMediator.h"

#include "TraceLog.h"
#include "Operators.h"
#include "ProductType.h"

#include <limits>
#include <stdexcept>
#include <utility>

OrderMediator::OrderMediator(Warehouse& warehouse, OrderManager& manager)
    : warehouse_(warehouse), manager_(manager) {}

Order& OrderMediator::placeOrder(const std::string& customer,
                                 const std::string& region,
                                 const std::vector<OrderLine>& lines,
                                 const std::shared_ptr<Delivery>& delivery,
                                 const Discount* discount) {
    if (delivery == nullptr) {
        throw std::invalid_argument("Delivery is required");
    }
    // 1 проверяем все строки до любых изменений
    const std::map<int, int> merged = mergeLines(lines);
    std::vector<OrderLine> reserved;
    for (const std::pair<const int, int>& line : merged) {
        Product& product = requireProduct(line.first);
        if (line.second > product.getAvailable()) {
            throw std::invalid_argument(
                "Not enough product " + std::to_string(line.first) + ": available " +
                std::to_string(product.getAvailable()) + ", requested " +
                std::to_string(line.second));
        }
        reserved.push_back(OrderLine{line.first, line.second});
    }

    // 2 собираем заказ, пока он не зарегистрирован его никто не видит
    std::unique_ptr<Order> order = manager_.prepareOrder(customer, region);
    for (const OrderLine& line : reserved) {
        const Product& product = requireProduct(line.productId);
        // цена фиксируется снимком при создании заказа
        order->addItem(std::make_shared<OrderItem>(
            line.productId, ProductType::getType(product), Quantity(line.quantity),
            product.getPrice()));
    }
    *delivery << *order;
    if (discount != nullptr) {
        *order + *discount;
    }

    // 3 резервируем, при ошибке откатываем уже сделанные резервы
    std::size_t done = 0;
    try {
        for (; done < reserved.size(); ++done) {
            requireProduct(reserved[done].productId).reserve(reserved[done].quantity);
        }
        Order& registered = manager_.registerOrder(std::move(order));
        reservations_[registered.getId()] = reserved;
        TraceLog::log("MEDIATOR", "place order",
                          std::to_string(registered.getId()) + " reserved " +
                              std::to_string(reserved.size()) + " line(s)");
        return registered;
    } catch (...) {
        for (std::size_t index = 0; index < done; ++index) {
            requireProduct(reserved[index].productId).releaseReserve(reserved[index].quantity);
        }
        throw;
    }
}

void OrderMediator::confirmPayment(int orderId) {
    Order& order = requireOrder(orderId);
    if (order.isPaid()) {
        throw std::logic_error("Order " + std::to_string(orderId) + " is already paid");
    }
    // оборот увеличит наблюдатель OrderManager один раз
    manager_.updateStatus(orderId, OrderStatus::Paid);
    TraceLog::log("MEDIATOR", "payment", "order " + std::to_string(orderId));
}

void OrderMediator::shipOrder(int orderId) {
    Order& order = requireOrder(orderId);
    if (order.getStatus() != OrderStatus::Paid) {
        throw std::logic_error("Order " + std::to_string(orderId) + " is " +
                               toString(order.getStatus()) + ", only paid can be shipped");
    }
    // доставка проверяется через тот же прокси до смены статуса и остатков
    const std::shared_ptr<Delivery> delivery = order.getDelivery();
    if (delivery == nullptr || !delivery->isAvailable(order)) {
        throw std::invalid_argument(
            "Delivery " + (delivery == nullptr ? std::string("-") : delivery->getName()) +
            " is not available for order " + std::to_string(orderId) +
            ", order stays paid");
    }
    auto found = reservations_.find(orderId);
    if (found == reservations_.end()) {
        throw std::logic_error("Order has no reservation");
    }
    requireReserve(found->second);

    manager_.updateStatus(orderId, OrderStatus::Shipped);
    for (const OrderLine& line : found->second) {
        // списание делает склад, он же пишет операцию отгрузки в журнал
        warehouse_.shipReserved(line.productId, line.quantity, orderId);
    }
    reservations_.erase(found);
    TraceLog::log("MEDIATOR", "ship", "order " + std::to_string(orderId));
}

void OrderMediator::confirmDelivery(int orderId) {
    requireOrder(orderId);
    manager_.updateStatus(orderId, OrderStatus::Delivered);
    TraceLog::log("MEDIATOR", "delivered", "order " + std::to_string(orderId));
}

void OrderMediator::cancelOrder(int orderId) {
    Order& order = requireOrder(orderId);
    if (order.getStatus() != OrderStatus::Pending &&
        order.getStatus() != OrderStatus::Paid) {
        throw std::logic_error("Order " + std::to_string(orderId) + " is " +
                               toString(order.getStatus()) + ", it cannot be cancelled");
    }
    auto found = reservations_.find(orderId);
    if (found == reservations_.end()) {
        throw std::logic_error("Order has no reservation");
    }
    requireReserve(found->second);

    // возврат денег делает наблюдатель, резерв снимается ровно один раз
    manager_.updateStatus(orderId, OrderStatus::Cancelled);
    for (const OrderLine& line : found->second) {
        requireProduct(line.productId).releaseReserve(line.quantity);
    }
    reservations_.erase(found);
    TraceLog::log("MEDIATOR", "cancel", "order " + std::to_string(orderId));
}

const std::vector<OrderLine>* OrderMediator::findReservation(int orderId) const {
    auto found = reservations_.find(orderId);
    return found == reservations_.end() ? nullptr : &found->second;
}

int OrderMediator::getReservedUnits() const {
    int total = 0;
    for (const auto& reservation : reservations_) {
        for (const OrderLine& line : reservation.second) {
            total += line.quantity;
        }
    }
    return total;
}

Order& OrderMediator::requireOrder(int orderId) {
    Order* order = manager_.findOrder(orderId);
    if (order == nullptr) {
        throw std::invalid_argument("Order " + std::to_string(orderId) + " not found");
    }
    return *order;
}

std::map<int, int> OrderMediator::mergeLines(const std::vector<OrderLine>& lines) const {
    if (lines.empty()) {
        throw std::invalid_argument("Order must contain at least one product");
    }
    // одинаковый товар в двух строках складывается в одну строку
    std::map<int, int> merged;
    for (const OrderLine& line : lines) {
        if (line.quantity <= 0) {
            throw std::invalid_argument("Ordered quantity must be positive");
        }
        int& total = merged[line.productId];
        if (total > std::numeric_limits<int>::max() - line.quantity) {
            throw std::overflow_error("Ordered quantity is too large");
        }
        total += line.quantity;
    }
    return merged;
}

Product& OrderMediator::requireProduct(int productId) {
    Product* product = warehouse_.findById(productId);
    if (product == nullptr) {
        throw std::invalid_argument("Product " + std::to_string(productId) +
                                    " not found in warehouse 1");
    }
    return *product;
}

void OrderMediator::requireReserve(const std::vector<OrderLine>& lines) {
    for (const OrderLine& line : lines) {
        if (requireProduct(line.productId).getReserved().getValue() < line.quantity) {
            throw std::logic_error("Reservation of product " +
                                   std::to_string(line.productId) + " is broken");
        }
    }
}
