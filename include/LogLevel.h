#pragma once

#include <string>

enum class LogLevel { Info, Warning, Error, Alert };

std::string toString(LogLevel level);
// явное чтение уровня из текста, false если текст не уровень журнала
bool parseLogLevel(const std::string& text, LogLevel& level);
