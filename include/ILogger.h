#pragma once

#include "ILogFormatter.h"
#include "LogEvent.h"

#include <memory>
#include <string>

// получатель журнала; логгер владеет ресурсом, поэтому не копируется
class ILogger {
public:
    ILogger() = default;
    ILogger(const ILogger& other) = delete;
    ILogger& operator=(const ILogger& other) = delete;
    virtual ~ILogger() = default;

    // событие: логгер сам форматирует его своим форматтером
    virtual void log(const LogEvent& event) = 0;
    virtual void setFormatter(std::unique_ptr<ILogFormatter> formatter) = 0;
    // готовая строка: форматирование уже сделал прокси, повторно не форматируется
    virtual void write(const std::string& line) = 0;
    // false у NullLogger: прокси тогда не тратит время на форматирование
    virtual bool isEnabled() const { return true; }
    virtual std::string getName() const = 0;
};

// для подсистем магазина: без логгера событие просто не пишется
void logTo(const std::shared_ptr<ILogger>& logger, LogLevel level,
           const std::string& source, const std::string& message);
bool isLogging(const std::shared_ptr<ILogger>& logger);
