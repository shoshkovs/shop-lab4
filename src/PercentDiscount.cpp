#include "PercentDiscount.h"

#include "Order.h"

#include <stdexcept>

PercentDiscount::PercentDiscount(int percent) : percent_(percent) {
    if (percent <= 0 || percent >= 100) {
        throw std::invalid_argument("Percent must be between 0 and 100");
    }
}

void PercentDiscount::apply(Order& order) const {
    // скидка меняет снимок цены строки, каталог склада не трогается
    for (const std::shared_ptr<OrderItem>& item : order.getItems()) {
        item->setUnitPrice(item->getUnitPrice().percentOf(100 - percent_));
    }
}

std::string PercentDiscount::getName() const {
    return "Percent " + std::to_string(percent_) + "%";
}
