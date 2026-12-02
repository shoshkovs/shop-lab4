#include "LogEvent.h"

#include <ctime>

LogEvent::LogEvent(LogLevel level, const std::string& source, const std::string& message)
    : LogEvent(getCurrentTimestamp(), level, source, message) {}

LogEvent::LogEvent(const std::string& timestamp, LogLevel level, const std::string& source,
                   const std::string& message)
    : timestamp(timestamp), level(level), source(source), message(message) {}

std::string LogEvent::getCurrentTimestamp() {
    const std::time_t now = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    char buffer[32];
    const std::size_t length =
        std::strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H:%M:%S", &local);
    return std::string(buffer, length);
}

std::string LogEvent::getDisplayTimestamp() const {
    std::string result = timestamp;
    if (result.size() > 10 && result[10] == 'T') {
        result[10] = ' ';
    }
    return result;
}
