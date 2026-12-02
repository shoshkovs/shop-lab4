#include "CashbackDiscount.h"

#include "Order.h"

#include <stdexcept>

CashbackDiscount::CashbackDiscount(int percent) : percent_(percent) {
    if (percent <= 0 || percent >= 100) {
        throw std::invalid_argument("Percent must be between 0 and 100");
    }
}

void CashbackDiscount::apply(Order& order) const {
    // цена не меняется, процент от товаров идет на бонусный счет
    order.addBonus(order.getItemsPrice().percentOf(percent_));
}

std::string CashbackDiscount::getName() const {
    return "Cashback " + std::to_string(percent_) + "%";
}
