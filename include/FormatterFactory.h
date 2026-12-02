#pragma once

#include "ILogFormatter.h"

#include <memory>
#include <string>

// фабричный метод: text, json или csv без учета регистра
std::unique_ptr<ILogFormatter> createFormatter(const std::string& type);
