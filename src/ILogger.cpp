#include "ILogger.h"

void logTo(const std::shared_ptr<ILogger>& logger, LogLevel level,
           const std::string& source, const std::string& message) {
    if (isLogging(logger)) {
        logger->log(LogEvent(level, source, message));
    }
}

bool isLogging(const std::shared_ptr<ILogger>& logger) {
    return logger != nullptr && logger->isEnabled();
}
