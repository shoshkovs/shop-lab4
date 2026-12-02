#include "Console.h"

#include "CommandErrors.h"
#include "InputParser.h"

#include <exception>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>

namespace {
bool readInteger(const std::string& prompt, int& value, int minimum, int maximum) {
    std::string line;
    while (true) {
        std::cout << prompt;
        if (!std::getline(std::cin, line)) {
            return false;
        }
        std::istringstream input(line);
        int number;
        char extra;
        if ((input >> number) && !(input >> extra) &&
            number >= minimum && number <= maximum) {
            value = number;
            return true;
        }
        std::cout << "Enter an integer from " << minimum
                  << " to " << maximum << ".\n";
    }
}
}

std::string executeLine(ShopFacade& shop, const CommandHandler& chain,
                        const std::string& line) {
    // разбор, выполнение и журнал теперь в ShopFacade::processInput
    return shop.processInput(chain, line);
}

int runConsole() {
    int firstCapacity, secondCapacity, limit;
    std::cout << "Shop console\nData is kept only until exit.\n";
    if (!readInteger("Warehouse 1 capacity: ", firstCapacity, 1, 1000000) ||
        !readInteger("Warehouse 2 capacity: ", secondCapacity, 1, 1000000) ||
        !readInteger("Active order limit per customer: ", limit, 1, 1000)) {
        return 0;
    }
    ShopFacade shop(firstCapacity, secondCapacity, limit);
    std::unique_ptr<CommandHandler> chain = makeCommandChain();
    std::cout << "Type help for commands, exit to quit.\n";

    std::string line;
    while (true) {
        std::cout << "\nshop:" << shop.getActiveNumber() << "> ";
        if (!std::getline(std::cin, line)) {
            break;
        }
        std::vector<std::string> tokens;
        try {
            tokens = tokenize(line);
        } catch (const std::exception&) {
        }
        if (tokens.size() == 1 && (tokens[0] == "exit" || tokens[0] == "quit")) {
            break;
        }
        const std::string result = executeLine(shop, *chain, line);
        if (!result.empty()) {
            std::cout << result << '\n';
        }
    }
    std::cout << "Goodbye.\n";
    return 0;
}
