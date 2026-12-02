#include "DeliveryProxy.h"

#include "TraceLog.h"
#include "Order.h"

#include <algorithm>
#include <stdexcept>

DeliveryProxy::DeliveryProxy(const std::shared_ptr<Delivery>& realDelivery,
                             const std::vector<std::string>& regions)
    : realDelivery_(realDelivery), regions_(regions), realCostCalls_(0) {
    if (realDelivery == nullptr) {
        throw std::invalid_argument("Real delivery cannot be null");
    }
}

Price DeliveryProxy::getCost(const Order& order) const {
    TraceLog::log("DELIVERY", getName() + " get cost",
                      "order " + std::to_string(order.getId()));
    if (!isAvailable(order)) {
        throw std::invalid_argument(getName() + " is not available for this order");
    }

    const double weight = order.getTotalWeight().getValue();
    auto cached = cache_.find(order.getId());
    // вес мог измениться после подарка или удаления товара
    if (cached != cache_.end() && cached->second.weight == weight) {
        TraceLog::log("DELIVERY", getName() + " cache", "hit");
        return cached->second.cost;
    }

    const Price cost = realDelivery_->getCost(order);
    ++realCostCalls_;
    cache_[order.getId()] = CachedCost{weight, cost};
    TraceLog::log("DELIVERY", getName() + " cache", "miss");
    return cost;
}

std::string DeliveryProxy::getEstimatedTime() const {
    return realDelivery_->getEstimatedTime();
}

bool DeliveryProxy::isAvailable(const Order& order) const {
    if (order.getTotalWeight().getValue() <= 0.0) {
        TraceLog::log("DELIVERY", getName() + " available", "empty order");
        return false;
    }
    if (std::find(regions_.begin(), regions_.end(), order.getRegion()) ==
        regions_.end()) {
        TraceLog::log("DELIVERY", getName() + " available",
                          "no service in " + order.getRegion());
        return false;
    }
    const bool available = realDelivery_->isAvailable(order);
    TraceLog::log("DELIVERY", getName() + " available",
                      available ? "yes" : "too heavy");
    return available;
}

std::string DeliveryProxy::getName() const {
    return realDelivery_->getName();
}

std::size_t DeliveryProxy::getRealCostCalls() const {
    return realCostCalls_;
}

const std::vector<std::string>& DeliveryProxy::getRegions() const {
    return regions_;
}

void DeliveryProxy::setRegionServed(const std::string& region, bool served) {
    if (region.empty()) {
        throw std::invalid_argument("Region cannot be empty");
    }
    auto found = std::find(regions_.begin(), regions_.end(), region);
    if (served && found == regions_.end()) {
        regions_.push_back(region);
    }
    if (!served && found != regions_.end()) {
        regions_.erase(found);
    }
    // настройки влияют на доставку, старые расчеты больше не используются
    cache_.clear();
    TraceLog::log("DELIVERY", getName() + " region " + region,
                      served ? "served" : "closed");
}
