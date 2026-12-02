#include "LoggingProxy.h"

#include "ConsoleLogger.h"
#include "FileLogger.h"
#include "FormatterFactory.h"
#include "NullLogger.h"
#include "TextFormatter.h"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <stdexcept>

namespace {
std::string lower(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char letter) { return std::tolower(letter); });
    return text;
}
}

LoggingProxy::LoggingProxy()
    : LoggingProxy(std::make_unique<ConsoleLogger>(), std::make_unique<TextFormatter>()) {}

LoggingProxy::LoggingProxy(std::unique_ptr<ILogger> logger,
                           std::unique_ptr<ILogFormatter> formatter)
    : currentLogger_(std::move(logger)), formatter_(std::move(formatter)), failedWrites_(0) {
    if (currentLogger_ == nullptr || formatter_ == nullptr) {
        throw std::invalid_argument("LoggingProxy needs a logger and a formatter");
    }
}

void LoggingProxy::log(const LogEvent& event) {
    if (!currentLogger_->isEnabled()) {
        return;
    }
    try {
        // форматирует только прокси, получатель пишет готовую строку,
        // поэтому вложенный прокси не создаст вторую запись того же события
        currentLogger_->write(formatter_->format(event));
    } catch (const std::exception& error) {
        recordFailure(error.what());
    } catch (...) {
        recordFailure("unknown log error");
    }
}

void LoggingProxy::setFormatter(std::unique_ptr<ILogFormatter> formatter) {
    if (formatter == nullptr) {
        throw std::invalid_argument("Formatter cannot be null");
    }
    formatter_ = std::move(formatter);
}

void LoggingProxy::write(const std::string& line) {
    if (!currentLogger_->isEnabled()) {
        return;
    }
    try {
        currentLogger_->write(line);
    } catch (const std::exception& error) {
        recordFailure(error.what());
    }
}

bool LoggingProxy::isEnabled() const {
    return currentLogger_->isEnabled();
}

std::string LoggingProxy::getName() const {
    return "proxy(" + getLoggerName() + ", " + getFormatterName() + ")";
}

void LoggingProxy::setLogger(std::unique_ptr<ILogger> logger) {
    if (logger == nullptr) {
        throw std::invalid_argument("Logger cannot be null");
    }
    if (logger.get() == this) {
        throw std::invalid_argument("LoggingProxy cannot wrap itself");
    }
    currentLogger_ = std::move(logger);
}

void LoggingProxy::setLoggerFromString(const std::string& type, const std::string& argument) {
    const std::string name = lower(type);
    if (name != "file" && !argument.empty()) {
        throw std::invalid_argument("Logger " + name + " has no arguments");
    }
    // новый логгер создается до замены: если файл не открылся, старый продолжает писать
    std::unique_ptr<ILogger> next;
    if (name == "console") {
        next = std::make_unique<ConsoleLogger>();
    } else if (name == "null") {
        next = std::make_unique<NullLogger>();
    } else if (name == "file") {
        if (argument.empty()) {
            throw std::invalid_argument("File logger needs a file name");
        }
        next = std::make_unique<FileLogger>(argument);
    } else {
        throw std::invalid_argument("Unknown logger: " + type + ". Use console, file or null");
    }
    setLogger(std::move(next));
}

void LoggingProxy::setFormatterFromString(const std::string& type) {
    setFormatter(createFormatter(type));
}

std::string LoggingProxy::getLoggerName() const {
    return currentLogger_->getName();
}

std::string LoggingProxy::getFormatterName() const {
    return formatter_->getName();
}

std::size_t LoggingProxy::getFailedWrites() const {
    return failedWrites_;
}

const std::string& LoggingProxy::getLastError() const {
    return lastError_;
}

void LoggingProxy::recordFailure(const std::string& reason) noexcept {
    // ошибка журнала не должна отменять операцию магазина
    ++failedWrites_;
    try {
        lastError_ = reason;
        std::cerr << "[logging] " << reason << '\n';
    } catch (...) {
    }
}
