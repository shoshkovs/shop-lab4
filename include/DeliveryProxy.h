#pragma once

#include "Delivery.h"

#include <cstddef>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

class DeliveryProxy : public Delivery {
public:
    DeliveryProxy(const std::shared_ptr<Delivery>& realDelivery,
                  const std::vector<std::string>& regions);

    Price getCost(const Order& order) const override;
    std::string getEstimatedTime() const override;
    bool isAvailable(const Order& order) const override;
    std::string getName() const override;

    std::size_t getRealCostCalls() const;
    const std::vector<std::string>& getRegions() const;
    // настройка обслуживаемых регионов, кеш при этом сбрасывается
    void setRegionServed(const std::string& region, bool served);

private:
    struct CachedCost {
        double weight;
        Price cost;
    };

    std::shared_ptr<Delivery> realDelivery_;
    std::vector<std::string> regions_;
    mutable std::unordered_map<int, CachedCost> cache_;
    mutable std::size_t realCostCalls_;
};
