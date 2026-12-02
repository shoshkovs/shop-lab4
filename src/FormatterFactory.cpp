#include "FormatterFactory.h"

#include "CsvFormatter.h"
#include "JsonFormatter.h"
#include "TextFormatter.h"

#include <algorithm>
#include <cctype>
#include <stdexcept>

std::unique_ptr<ILogFormatter> createFormatter(const std::string& type) {
    std::string name = type;
    std::transform(name.begin(), name.end(), name.begin(),
                   [](unsigned char letter) { return std::tolower(letter); });
    if (name == "text") {
        return std::make_unique<TextFormatter>();
    }
    if (name == "json") {
        return std::make_unique<JsonFormatter>();
    }
    if (name == "csv") {
        return std::make_unique<CsvFormatter>();
    }
    throw std::invalid_argument("Unknown log format: " + type + ". Use text, json or csv");
}
