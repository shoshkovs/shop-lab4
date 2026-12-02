#include "Price.h"

#include <limits>
#include <stdexcept>

namespace {
const std::int64_t maxKopecks = std::numeric_limits<std::int64_t>::max() / 1000;
}

Price::Price(std::int64_t kopecks) : value_(0) {
    setValue(kopecks);
}

Price Price::fromRubles(std::int64_t rubles, int kopecks) {
    if (rubles < 0 || kopecks < 0 || kopecks > 99) {
        throw std::invalid_argument("Price cannot be negative");
    }
    if (rubles > maxKopecks / 100) {
        throw std::overflow_error("Price is too large");
    }
    return Price(rubles * 100 + kopecks);
}

std::int64_t Price::getValue() const {
    return value_;
}

void Price::setValue(std::int64_t kopecks) {
    if (kopecks < 0) {
        throw std::invalid_argument("Price cannot be negative");
    }
    if (kopecks > maxKopecks) {
        throw std::overflow_error("Price is too large");
    }
    value_ = kopecks;
}

Price Price::operator+(const Price& other) const {
    return Price(value_ + other.value_);
}

Price Price::operator-(const Price& other) const {
    return Price(value_ - other.value_);
}

Price Price::operator*(int quantity) const {
    if (quantity < 0) {
        throw std::invalid_argument("Quantity cannot be negative");
    }
    if (quantity != 0 && value_ > maxKopecks / quantity) {
        throw std::overflow_error("Price is too large");
    }
    return Price(value_ * quantity);
}

bool Price::operator==(const Price& other) const {
    return value_ == other.value_;
}

bool Price::operator!=(const Price& other) const {
    return value_ != other.value_;
}

Price Price::percentOf(int percent) const {
    if (percent < 0 || percent > 100) {
        throw std::invalid_argument("Percent must be from 0 to 100");
    }
    // половина копейки округляется вверх
    return Price((value_ * percent + 50) / 100);
}

std::string Price::toString() const {
    const std::int64_t kopecks = value_ % 100;
    return std::to_string(value_ / 100) + (kopecks < 10 ? ".0" : ".") +
           std::to_string(kopecks);
}
