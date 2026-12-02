#include "CsvFormatter.h"

#include <sstream>

namespace {
// разделитель и переводы строк внутри поля заменяются пробелами,
// поэтому каждая запись это ровно одна строка из четырех полей
std::string csvField(std::string text) {
    for (char& symbol : text) {
        if (symbol == ';' || symbol == '\n' || symbol == '\r') {
            symbol = ' ';
        }
    }
    return text;
}
}

std::string CsvFormatter::format(const LogEvent& event) const {
    std::ostringstream output;
    output << csvField(event.getDisplayTimestamp()) << ';' << toString(event.level) << ';'
           << csvField(event.source) << ';' << csvField(event.message);
    return output.str();
}

std::string CsvFormatter::getName() const {
    return "csv";
}
