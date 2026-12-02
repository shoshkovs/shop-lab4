#pragma once

#include "Price.h"
#include "ProductType.h"
#include "Quantity.h"
#include "Weight.h"

#include <memory>

// строка заказа: ID товара склада, заказанное количество и снимок цены
class OrderItem {
public:
    OrderItem(int productId,
              const std::shared_ptr<ProductType>& type,
              const Quantity& quantity,
              const Price& unitPrice);

    int getProductId() const;
    const Quantity& getQuantity() const;
    const Price& getUnitPrice() const;
    const ProductType& getType() const;

    Weight getWeight() const;
    Price getTotalPrice() const;
    void setUnitPrice(const Price& price);

private:
    int productId_;
    Quantity quantity_;
    Price unitPrice_;
    std::shared_ptr<ProductType> type_;
};
