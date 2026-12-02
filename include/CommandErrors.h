#pragma once

#include <stdexcept>
#include <string>

// команда не распознана ни одним обработчиком цепочки
class UnknownCommandError : public std::runtime_error {
public:
    explicit UnknownCommandError(const std::string& input)
        : std::runtime_error("Unknown command: " + input + ". Type help") {}
};

// команда известна, но аргументы не подходят под грамматику
class CommandSyntaxError : public std::runtime_error {
public:
    CommandSyntaxError(const std::string& usage, const std::string& reason)
        : std::runtime_error("Invalid arguments: " + reason + ". Usage: " + usage) {}
};
