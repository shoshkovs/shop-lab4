#pragma once

#include "Command.h"

#include <string>

// set_logger: сменить получателя журнала через LoggingProxy
class SetLoggerCommand : public Command {
public:
    SetLoggerCommand(const std::string& type, const std::string& argument);
    std::string execute(ShopFacade& shop) const override;
    std::string getName() const override;
    bool isLoggingControl() const override;

private:
    std::string type_;
    std::string argument_;
};

// set_format: сменить форматтер журнала через LoggingProxy
class SetFormatCommand : public Command {
public:
    explicit SetFormatCommand(const std::string& type);
    std::string execute(ShopFacade& shop) const override;
    std::string getName() const override;
    bool isLoggingControl() const override;

private:
    std::string type_;
};
