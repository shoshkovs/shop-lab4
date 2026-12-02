#pragma once

#include "ILogger.h"

#include <memory>
#include <string>

// единая точка записи ошибок: источник ERROR, уровень ERROR по умолчанию
class ErrorHandler {
public:
    explicit ErrorHandler(std::shared_ptr<ILogger> logger = nullptr);

    void setLogger(std::shared_ptr<ILogger> logger);
    // context это действие, в котором произошла ошибка, например "ship order"
    void reportError(const std::string& context, const std::string& message,
                     LogLevel level = LogLevel::Error) const;

private:
    std::shared_ptr<ILogger> logger_;
};
