#pragma once

#include "Delivery.h"

#include <cstdint>

class PostDelivery : public Delivery {
public:
    Price getCost(const Order& order) const override;
    std::string getEstimatedTime() const override;
    bool isAvailable(const Order& order) const override;
    std::string getName() const override;

    static Price getTariff();
    static double getMaxWeight();

private:
    static constexpr std::int64_t costKopecks_ = 20000;
    static constexpr double maxWeight_ = 10.0;
};
