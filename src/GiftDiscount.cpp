#include "GiftDiscount.h"

#include "Order.h"
#include "ProductType.h"

#include <memory>

GiftDiscount::GiftDiscount(int giftId, const std::string& name, const Weight& weight)
    : giftId_(giftId), name_(name), weight_(weight) {}

void GiftDiscount::apply(Order& order) const {
    std::shared_ptr<OrderItem> gift = std::make_shared<OrderItem>(
        giftId_, ProductType::getType(name_, "Gift", weight_), Quantity(1), Price(0));
    order.addItem(gift);
}

std::string GiftDiscount::getName() const {
    return "Gift " + name_;
}
