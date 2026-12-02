#pragma once

#include "OrderMediator.h"
#include "Price.h"
#include "Weight.h"

#include <string>
#include <vector>

// граница приложения: строки пользователя превращаются в Price Weight и числа
std::vector<std::string> tokenize(const std::string& line);
bool parseInteger(const std::string& token, int& value);
bool parsePrice(const std::string& token, Price& price);
bool parseWeight(const std::string& token, Weight& weight);
bool parseOrderLine(const std::string& token, OrderLine& line);
