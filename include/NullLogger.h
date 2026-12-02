#pragma once

#include "ILogger.h"

// пустой логгер: журнал выключен, ничего не пишет и не форматирует
class NullLogger : public ILogger {
public:
    void log(const LogEvent& event) override;
    void setFormatter(std::unique_ptr<ILogFormatter> formatter) override;
    void write(const std::string& line) override;
    bool isEnabled() const override;
    std::string getName() const override;
};
