#pragma once

#include "FormattedLogger.h"

#include <iostream>
#include <memory>

// пишет в поток, по умолчанию std::cout; поток не принадлежит логгеру
class ConsoleLogger : public FormattedLogger {
public:
    explicit ConsoleLogger(std::ostream& output = std::cout,
                           std::unique_ptr<ILogFormatter> formatter = nullptr);

    void write(const std::string& line) override;
    std::string getName() const override;

private:
    std::ostream& output_;
};
