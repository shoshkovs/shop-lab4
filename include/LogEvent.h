#pragma once

#include "LogLevel.h"

#include <string>

// источники событий магазина
namespace LogSource {
constexpr const char* User = "USER";
constexpr const char* Order = "ORDER";
constexpr const char* Price = "PRICE";
constexpr const char* Warehouse = "WAREHOUSE";
constexpr const char* Error = "ERROR";
}

// одно событие журнала, формат строки выбирает форматтер
struct LogEvent {
    LogEvent(LogLevel level, const std::string& source, const std::string& message);
    // явная метка времени нужна тестам и повторному чтению журнала
    LogEvent(const std::string& timestamp, LogLevel level, const std::string& source,
             const std::string& message);

    // локальное время в ISO 8601 без зоны: 2025-04-07T14:23:01
    static std::string getCurrentTimestamp();
    // то же время для текста и CSV: 2025-04-07 14:23:01
    std::string getDisplayTimestamp() const;

    std::string timestamp;
    LogLevel level;
    std::string source;
    std::string message;
};
