#pragma once

#include <stdexcept>
#include <string>

// файл журнала не открылся, логгер не создается
class LogFileError : public std::runtime_error {
public:
    explicit LogFileError(const std::string& message) : std::runtime_error(message) {}
};

// запись в открытый журнал не удалась
class LogWriteError : public std::runtime_error {
public:
    explicit LogWriteError(const std::string& message) : std::runtime_error(message) {}
};
