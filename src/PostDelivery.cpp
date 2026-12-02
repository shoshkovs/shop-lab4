#include "PostDelivery.h"

#include "Order.h"

#include <stdexcept>

Price PostDelivery::getCost(const Order& order) const {
    if (!isAvailable(order)) {
        throw std::invalid_argument("Post: order is heavier than 10 kg");
    }
    return getTariff();
}

std::string PostDelivery::getEstimatedTime() const {
    return "5-10 days";
}

bool PostDelivery::isAvailable(const Order& order) const {
    return order.getTotalWeight().getValue() <= maxWeight_;
}

std::string PostDelivery::getName() const {
    return "Post";
}

Price PostDelivery::getTariff() {
    return Price(costKopecks_);
}

double PostDelivery::getMaxWeight() {
    return maxWeight_;
}
