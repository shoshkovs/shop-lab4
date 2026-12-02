#pragma once

#include <cstdint>
#include <string>

// денежная сумма в рублях, хранится в целых копейках
class Price {
public:
    explicit Price(std::int64_t kopecks = 0);

    static Price fromRubles(std::int64_t rubles, int kopecks = 0);

    std::int64_t getValue() const;
    void setValue(std::int64_t kopecks);

    Price operator+(const Price& other) const;
    Price operator-(const Price& other) const;
    Price operator*(int quantity) const;
    bool operator==(const Price& other) const;
    bool operator!=(const Price& other) const;

    // процент от суммы с округлением до копейки
    Price percentOf(int percent) const;
    std::string toString() const;

private:
    std::int64_t value_;
};
