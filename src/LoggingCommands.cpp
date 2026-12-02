#include "LoggingCommands.h"

#include "ShopFacade.h"

SetLoggerCommand::SetLoggerCommand(const std::string& type, const std::string& argument)
    : type_(type), argument_(argument) {}

std::string SetLoggerCommand::execute(ShopFacade& shop) const {
    shop.setLogger(type_, argument_);
    return "Logger: " + shop.getLogger().getLoggerName() + ".";
}

std::string SetLoggerCommand::getName() const {
    return "set_logger";
}

bool SetLoggerCommand::isLoggingControl() const {
    return true;
}

SetFormatCommand::SetFormatCommand(const std::string& type) : type_(type) {}

std::string SetFormatCommand::execute(ShopFacade& shop) const {
    shop.setLogFormat(type_);
    return "Log format: " + shop.getLogger().getFormatterName() + ".";
}

std::string SetFormatCommand::getName() const {
    return "set_format";
}

bool SetFormatCommand::isLoggingControl() const {
    return true;
}
