#include "InputParser.h"

#include "CommandErrors.h"

#include <cctype>
#include <cmath>
#include <limits>
#include <sstream>

std::vector<std::string> tokenize(const std::string& line) {
    std::vector<std::string> tokens;
    std::string current;
    bool quoted = false;
    bool hasToken = false;
    for (char symbol : line) {
        if (symbol == '"') {
            quoted = !quoted;
            hasToken = true;
        } else if (!quoted && std::isspace(static_cast<unsigned char>(symbol))) {
            if (hasToken) {
                tokens.push_back(current);
                current.clear();
                hasToken = false;
            }
        } else {
            current += symbol;
            hasToken = true;
        }
    }
    if (quoted) {
        throw CommandSyntaxError("text with spaces goes in \"double quotes\"",
                                 "closing quote is missing");
    }
    if (hasToken) {
        tokens.push_back(current);
    }
    return tokens;
}

bool parseInteger(const std::string& token, int& value) {
    if (token.empty() || token.size() > 11) {
        return false;
    }
    std::size_t index = token[0] == '-' || token[0] == '+' ? 1 : 0;
    if (index == token.size()) {
        return false;
    }
    for (std::size_t position = index; position < token.size(); ++position) {
        if (!std::isdigit(static_cast<unsigned char>(token[position]))) {
            return false;
        }
    }
    const long long number = std::stoll(token);
    if (number < std::numeric_limits<int>::min() ||
        number > std::numeric_limits<int>::max()) {
        return false;
    }
    value = static_cast<int>(number);
    return true;
}

bool parsePrice(const std::string& token, Price& price) {
    // рубли и до двух знаков копеек, без знака и экспоненты
    const std::size_t dot = token.find('.');
    const std::string rubles = token.substr(0, dot);
    const std::string kopecks = dot == std::string::npos ? "" : token.substr(dot + 1);
    if (rubles.empty() || rubles.size() > 12 ||
        (dot != std::string::npos && (kopecks.empty() || kopecks.size() > 2))) {
        return false;
    }
    for (char digit : rubles + kopecks) {
        if (!std::isdigit(static_cast<unsigned char>(digit))) {
            return false;
        }
    }
    const int cents = kopecks.empty() ? 0
                      : std::stoi(kopecks) * (kopecks.size() == 1 ? 10 : 1);
    price = Price::fromRubles(std::stoll(rubles), cents);
    return true;
}

bool parseWeight(const std::string& token, Weight& weight) {
    std::istringstream input(token);
    double value;
    char extra;
    if (!(input >> value) || (input >> extra) || !std::isfinite(value) || value < 0.0) {
        return false;
    }
    weight = Weight(value);
    return true;
}

bool parseOrderLine(const std::string& token, OrderLine& line) {
    const std::size_t colon = token.find(':');
    if (colon == std::string::npos) {
        return false;
    }
    int id;
    int quantity;
    if (!parseInteger(token.substr(0, colon), id) ||
        !parseInteger(token.substr(colon + 1), quantity) || id <= 0 || quantity <= 0) {
        return false;
    }
    line = OrderLine{id, quantity};
    return true;
}
