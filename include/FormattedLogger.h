#pragma once

#include "ILogger.h"

#include <memory>

// общая часть консольного и файлового логгера: свой форматтер для прямого использования
class FormattedLogger : public ILogger {
public:
    explicit FormattedLogger(std::unique_ptr<ILogFormatter> formatter);

    void log(const LogEvent& event) override;
    void setFormatter(std::unique_ptr<ILogFormatter> formatter) override;
    const ILogFormatter& getFormatter() const;

protected:
    std::unique_ptr<ILogFormatter> formatter_;
};
