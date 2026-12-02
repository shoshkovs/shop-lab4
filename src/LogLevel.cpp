#include "LogLevel.h"

#include <algorithm>
#include <cctype>

std::string toString(LogLevel level) {
    switch (level) {
        case LogLevel::Info:
            return "INFO";
        case LogLevel::Warning:
            return "WARNING";
        case LogLevel::Error:
            return "ERROR";
        case LogLevel::Alert:
            return "ALERT";
    }
    return "INFO";
}

bool parseLogLevel(const std::string& text, LogLevel& level) {
    std::string upper = text;
    std::transform(upper.begin(), upper.end(), upper.begin(),
                   [](unsigned char letter) { return std::toupper(letter); });
    for (LogLevel candidate :
         {LogLevel::Info, LogLevel::Warning, LogLevel::Error, LogLevel::Alert}) {
        if (toString(candidate) == upper) {
            level = candidate;
            return true;
        }
    }
    return false;
}
