#pragma once

#include "Delivery.h"

#include <cstdint>

class CourierDelivery : public Delivery {
public:
    Price getCost(const Order& order) const override;
    std::string getEstimatedTime() const override;
    bool isAvailable(const Order& order) const override;
    std::string getName() const override;

    static Price getTariff();
    static double getMaxWeight();

private:
    static constexpr std::int64_t costKopecks_ = 50000;
    static constexpr double maxWeight_ = 20.0;
};
