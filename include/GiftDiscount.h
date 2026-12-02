#pragma once

#include "Discount.h"
#include "Weight.h"

#include <string>

// подарок это рекламная позиция не со склада, цена 0, вес учитывается доставкой
class GiftDiscount : public Discount {
public:
    GiftDiscount(int giftId, const std::string& name, const Weight& weight);

    void apply(Order& order) const override;
    std::string getName() const override;

private:
    int giftId_;
    std::string name_;
    Weight weight_;
};
