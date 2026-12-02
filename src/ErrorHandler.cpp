#include "ErrorHandler.h"

ErrorHandler::ErrorHandler(std::shared_ptr<ILogger> logger) : logger_(std::move(logger)) {}

void ErrorHandler::setLogger(std::shared_ptr<ILogger> logger) {
    logger_ = std::move(logger);
}

void ErrorHandler::reportError(const std::string& context, const std::string& message,
                               LogLevel level) const {
    logTo(logger_, level, LogSource::Error,
          context.empty() ? message : context + ": " + message);
}
