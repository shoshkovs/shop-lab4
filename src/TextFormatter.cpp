#include "TextFormatter.h"

#include <sstream>

namespace {
// одна запись журнала занимает одну строку
std::string singleLine(std::string text) {
    for (char& symbol : text) {
        if (symbol == '\n' || symbol == '\r') {
            symbol = ' ';
        }
    }
    return text;
}
}

std::string TextFormatter::format(const LogEvent& event) const {
    std::ostringstream output;
    output << '[' << event.getDisplayTimestamp() << "] [" << toString(event.level)
           << "] [" << singleLine(event.source) << "] " << singleLine(event.message);
    return output.str();
}

std::string TextFormatter::getName() const {
    return "text";
}
