#pragma once

#include "Discount.h"

class PercentDiscount : public Discount {
public:
    explicit PercentDiscount(int percent);

    void apply(Order& order) const override;
    std::string getName() const override;

private:
    int percent_;
};
