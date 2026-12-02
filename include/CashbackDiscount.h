#pragma once

#include "Discount.h"

class CashbackDiscount : public Discount {
public:
    explicit CashbackDiscount(int percent);

    void apply(Order& order) const override;
    std::string getName() const override;

private:
    int percent_;
};
