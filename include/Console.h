#pragma once

#include "CommandHandler.h"
#include "ShopFacade.h"

#include <string>

// одна строка ввода: токены, цепочка, команда, фасад; ошибки возвращаются текстом
std::string executeLine(ShopFacade& shop, const CommandHandler& chain,
                        const std::string& line);
int runConsole();
