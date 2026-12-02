#include "OrderItem.h"

#include <stdexcept>

OrderItem::OrderItem(int productId,
                     const std::shared_ptr<ProductType>& type,
                     const Quantity& quantity,
                     const Price& unitPrice)
    : productId_(productId), quantity_(quantity), unitPrice_(unitPrice), type_(type) {
    if (productId <= 0) {
        throw std::invalid_argument("Product ID must be positive");
    }
    if (type == nullptr) {
        throw std::invalid_argument("Product type cannot be null");
    }
    if (quantity.getValue() <= 0) {
        throw std::invalid_argument("Ordered quantity must be positive");
    }
}

int OrderItem::getProductId() const {
    return productId_;
}

const Quantity& OrderItem::getQuantity() const {
    return quantity_;
}

const Price& OrderItem::getUnitPrice() const {
    return unitPrice_;
}

const ProductType& OrderItem::getType() const {
    return *type_;
}

Weight OrderItem::getWeight() const {
    return Weight(type_->getUnitWeight().getValue() * quantity_.getValue());
}

Price OrderItem::getTotalPrice() const {
    return unitPrice_ * quantity_.getValue();
}

void OrderItem::setUnitPrice(const Price& price) {
    unitPrice_ = price;
}
