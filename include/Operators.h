#pragma once

#include "Delivery.h"
#include "Discount.h"
#include "Order.h"
#include "Product.h"
#include "Warehouse.h"

#include <ostream>
#include <sstream>
#include <string>

Order& operator+(Order& order, const Discount& discount);
Order& operator<<(Delivery& delivery, Order& order);

// единое строковое представление ключевых классов
std::ostream& operator<<(std::ostream& output, const Order& order);
std::ostream& operator<<(std::ostream& output, const Product& product);
std::ostream& operator<<(std::ostream& output, const Warehouse& warehouse);

// любой объект с operator<< одинаково превращается в текст сообщения журнала
template <typename T>
std::string toLogString(const T& value) {
    std::ostringstream output;
    output << value;
    return output.str();
}
