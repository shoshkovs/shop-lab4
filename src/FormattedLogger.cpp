#include "FormattedLogger.h"

#include "TextFormatter.h"

#include <stdexcept>

FormattedLogger::FormattedLogger(std::unique_ptr<ILogFormatter> formatter)
    : formatter_(formatter != nullptr ? std::move(formatter)
                                      : std::make_unique<TextFormatter>()) {}

void FormattedLogger::log(const LogEvent& event) {
    write(formatter_->format(event));
}

void FormattedLogger::setFormatter(std::unique_ptr<ILogFormatter> formatter) {
    if (formatter == nullptr) {
        throw std::invalid_argument("Formatter cannot be null");
    }
    formatter_ = std::move(formatter);
}

const ILogFormatter& FormattedLogger::getFormatter() const {
    return *formatter_;
}
