#pragma once

#include "LogEvent.h"

#include <string>

// адаптер: приводит LogEvent к строке нужного формата
class ILogFormatter {
public:
    virtual ~ILogFormatter() = default;

    virtual std::string format(const LogEvent& event) const = 0;
    virtual std::string getName() const = 0;
};
