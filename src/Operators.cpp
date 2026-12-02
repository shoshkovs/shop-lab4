#include "Operators.h"

#include <stdexcept>
#include <string>

Order& operator+(Order& order, const Discount& discount) {
    order.applyDiscount(discount);
    return order;
}

Order& operator<<(Delivery& delivery, Order& order) {
    // доставка хранится в shared_ptr, поэтому берем общий указатель на нее
    order.setDelivery(delivery.shared_from_this());
    return order;
}

std::ostream& operator<<(std::ostream& output, const Order& order) {
    output << "Order " << order.getId() << " | " << order.getCustomer()
           << " | " << toString(order.getStatus())
           << " | items=" << order.getItems().size()
           << " | weight=" << order.getTotalWeight().getValue()
           << " | goods=" << order.getItemsPrice().toString();
    std::string delivery = "-";
    std::string total = "unavailable";
    try {
        delivery = order.getDeliveryCost().toString();
        total = order.getTotalPrice().toString();
    } catch (const std::invalid_argument&) {
        // доставка до оплаты стала недоступна, сумму показать нельзя
        delivery = "unavailable";
    }
    if (order.getDelivery() != nullptr) {
        output << " | " << order.getDelivery()->getName() << " " << delivery;
    }
    output << " | total=" << total
           << " | bonus=" << order.getBonus().toString();
    return output;
}

std::ostream& operator<<(std::ostream& output, const Product& product) {
    // getInfo виртуальный, поэтому вид товара печатается без приведения типа
    output << product.getInfo();
    return output;
}

std::ostream& operator<<(std::ostream& output, const Warehouse& warehouse) {
    output << "Warehouse";
    if (!warehouse.getName().empty()) {
        output << ' ' << warehouse.getName();
    }
    output << ": " << warehouse.getSize() << '/' << warehouse.getMaxSize()
           << " positions | Stock: " << warehouse.getStockSummary();
    return output;
}
