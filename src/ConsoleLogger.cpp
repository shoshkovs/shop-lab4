#include "ConsoleLogger.h"

#include "LogErrors.h"

ConsoleLogger::ConsoleLogger(std::ostream& output, std::unique_ptr<ILogFormatter> formatter)
    : FormattedLogger(std::move(formatter)), output_(output) {}

void ConsoleLogger::write(const std::string& line) {
    output_ << line << '\n';
    if (!output_) {
        throw LogWriteError("Cannot write log line to console");
    }
}

std::string ConsoleLogger::getName() const {
    return "console";
}
