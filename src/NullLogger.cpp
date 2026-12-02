#include "NullLogger.h"

void NullLogger::log(const LogEvent&) {}

void NullLogger::setFormatter(std::unique_ptr<ILogFormatter>) {}

void NullLogger::write(const std::string&) {}

bool NullLogger::isEnabled() const {
    return false;
}

std::string NullLogger::getName() const {
    return "null";
}
