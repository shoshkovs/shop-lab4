#include "CourierDelivery.h"

#include "Order.h"

#include <stdexcept>

Price CourierDelivery::getCost(const Order& order) const {
    if (!isAvailable(order)) {
        throw std::invalid_argument("Courier: order is heavier than 20 kg");
    }
    return getTariff();
}

std::string CourierDelivery::getEstimatedTime() const {
    return "1-2 days";
}

bool CourierDelivery::isAvailable(const Order& order) const {
    return order.getTotalWeight().getValue() <= maxWeight_;
}

std::string CourierDelivery::getName() const {
    return "Courier";
}

Price CourierDelivery::getTariff() {
    return Price(costKopecks_);
}

double CourierDelivery::getMaxWeight() {
    return maxWeight_;
}
