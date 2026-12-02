#include "Quantity.h"

#include <limits>
#include <stdexcept>

Quantity::Quantity(int value) {
    setValue(value);
}

int Quantity::getValue() const {
    return value_;
}

void Quantity::setValue(int value) {
    if (value < 0) {
        throw std::invalid_argument("Quantity cannot be negative");
    }
    value_ = value;
}

void Quantity::change(int delta) {
    // сумма считается в long long, чтобы не переполнить int
    const long long result = static_cast<long long>(value_) + delta;
    if (result > std::numeric_limits<int>::max()) {
        throw std::overflow_error("Quantity is too large");
    }
    setValue(static_cast<int>(result < 0 ? -1 : result));
}
