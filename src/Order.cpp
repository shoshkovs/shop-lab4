#include "Order.h"

#include "Delivery.h"
#include "Discount.h"
#include "TraceLog.h"

#include <algorithm>
#include <stdexcept>

Order::Order(int id, const std::string& customer, const std::string& region)
    : id_(id),
      customer_(customer),
      region_(region),
      status_(OrderStatus::Pending),
      freeDelivery_(false),
      bonus_(0),
      paid_(false),
      paidDelivery_(0),
      paidAmount_(0) {
    if (id <= 0) {
        throw std::invalid_argument("Order ID must be positive");
    }
    if (customer.empty()) {
        throw std::invalid_argument("Customer cannot be empty");
    }
}

Order::Order(const Order& other)
    : IObservable(),
      id_(other.id_),
      customer_(other.customer_),
      region_(other.region_),
      status_(other.status_),
      delivery_(other.delivery_),
      discounts_(other.discounts_),
      freeDelivery_(other.freeDelivery_),
      bonus_(other.bonus_),
      paid_(other.paid_),
      paidDelivery_(other.paidDelivery_),
      paidAmount_(other.paidAmount_) {
    for (const std::shared_ptr<OrderItem>& item : other.items_) {
        // отдельная строка, иначе скидка на копии изменит цену в оригинале
        items_.push_back(std::make_shared<OrderItem>(*item));
    }
}

Order& Order::operator=(const Order& other) {
    if (this == &other) {
        return *this;
    }
    // сначала делаем глубокую копию, чтобы при ошибке старые данные остались
    Order copy(other);
    id_ = copy.id_;
    customer_ = std::move(copy.customer_);
    region_ = std::move(copy.region_);
    items_ = std::move(copy.items_);
    status_ = copy.status_;
    delivery_ = std::move(copy.delivery_);
    discounts_ = std::move(copy.discounts_);
    freeDelivery_ = copy.freeDelivery_;
    bonus_ = copy.bonus_;
    paid_ = copy.paid_;
    paidDelivery_ = copy.paidDelivery_;
    paidAmount_ = copy.paidAmount_;
    // подписчики остаются свои, базовый класс не меняем
    return *this;
}

int Order::getId() const {
    return id_;
}

const std::string& Order::getCustomer() const {
    return customer_;
}

const std::string& Order::getRegion() const {
    return region_;
}

OrderStatus Order::getStatus() const {
    return status_;
}

const std::vector<std::shared_ptr<OrderItem>>& Order::getItems() const {
    return items_;
}

const std::vector<std::string>& Order::getDiscounts() const {
    return discounts_;
}

std::shared_ptr<Delivery> Order::getDelivery() const {
    return delivery_;
}

void Order::addItem(const std::shared_ptr<OrderItem>& item) {
    requirePending("add item");
    if (item == nullptr) {
        throw std::invalid_argument("Item cannot be null");
    }
    items_.push_back(item);
    TraceLog::log("ORDER", "add item", item->getType().getName());
}

bool Order::removeItem(int productId) {
    requirePending("remove item");
    auto found = std::find_if(items_.begin(), items_.end(),
                              [productId](const std::shared_ptr<OrderItem>& item) {
                                  return item->getProductId() == productId;
                              });
    if (found == items_.end()) {
        return false;
    }
    items_.erase(found);
    TraceLog::log("ORDER", "remove item", std::to_string(productId));
    return true;
}

Weight Order::getTotalWeight() const {
    double total = 0.0;
    for (const std::shared_ptr<OrderItem>& item : items_) {
        total += item->getWeight().getValue();
    }
    return Weight(total);
}

Price Order::getItemsPrice() const {
    Price total(0);
    for (const std::shared_ptr<OrderItem>& item : items_) {
        total = total + item->getTotalPrice();
    }
    return total;
}

Price Order::getDeliveryCost() const {
    if (paid_) {
        return paidDelivery_;
    }
    if (delivery_ == nullptr || freeDelivery_) {
        return Price(0);
    }
    return delivery_->getCost(*this);
}

Price Order::getTotalPrice() const {
    if (paid_) {
        return paidAmount_;
    }
    return getItemsPrice() + getDeliveryCost();
}

bool Order::isPaid() const {
    return paid_;
}

const Price& Order::getPaidAmount() const {
    return paidAmount_;
}

void Order::setStatus(OrderStatus newStatus) {
    const bool allowed =
        (status_ == OrderStatus::Pending &&
         (newStatus == OrderStatus::Paid || newStatus == OrderStatus::Cancelled)) ||
        (status_ == OrderStatus::Paid &&
         (newStatus == OrderStatus::Shipped || newStatus == OrderStatus::Cancelled)) ||
        (status_ == OrderStatus::Shipped && newStatus == OrderStatus::Delivered);
    if (!allowed) {
        throw std::logic_error("Cannot change status from " + toString(status_) +
                               " to " + toString(newStatus));
    }
    if (newStatus == OrderStatus::Shipped && delivery_ == nullptr) {
        throw std::logic_error("Delivery is not assigned");
    }

    if (newStatus == OrderStatus::Paid) {
        // сумма считается до смены статуса, при ошибке заказ останется pending
        const Price delivery = getDeliveryCost();
        paidAmount_ = getItemsPrice() + delivery;
        paidDelivery_ = delivery;
        paid_ = true;
    }

    const OrderStatus oldStatus = status_;
    status_ = newStatus;
    TraceLog::log("ORDER", "status",
                      toString(oldStatus) + " -> " + toString(newStatus));
    notify(OrderEvent(id_, oldStatus, newStatus));
}

void Order::applyDiscount(const Discount& discount) {
    requirePending("apply discount");
    discount.apply(*this);
    discounts_.push_back(discount.getName());
    TraceLog::log("DISCOUNT", "apply", discount.getName());
}

void Order::setDelivery(const std::shared_ptr<Delivery>& delivery) {
    requirePending("set delivery");
    if (delivery == nullptr) {
        throw std::invalid_argument("Delivery cannot be null");
    }
    if (!delivery->isAvailable(*this)) {
        throw std::invalid_argument(delivery->getName() +
                                    " is not available for this order");
    }
    delivery_ = delivery;
    TraceLog::log("DELIVERY", "assign", delivery->getName());
}

void Order::setFreeDelivery(bool freeDelivery) {
    freeDelivery_ = freeDelivery;
}

bool Order::hasFreeDelivery() const {
    return freeDelivery_;
}

void Order::addBonus(const Price& amount) {
    bonus_ = bonus_ + amount;
}

const Price& Order::getBonus() const {
    return bonus_;
}

void Order::requirePending(const std::string& operation) const {
    if (status_ != OrderStatus::Pending) {
        throw std::logic_error("Cannot " + operation + " after payment");
    }
}
