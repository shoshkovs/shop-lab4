#include "CommandHandler.h"

#include "CommandErrors.h"
#include "InfoCommands.h"
#include "InputParser.h"
#include "LoggingCommands.h"
#include "OrderCommands.h"
#include "ProductCommands.h"

#include <algorithm>
#include <cctype>

namespace {
std::string lower(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char letter) { return std::tolower(letter); });
    return text;
}

std::string joinTokens(const std::vector<std::string>& tokens) {
    std::string result;
    for (const std::string& token : tokens) {
        result += (result.empty() ? "" : " ") + token;
    }
    return result;
}
}

CommandHandler& CommandHandler::setNext(std::unique_ptr<CommandHandler> next) {
    next_ = std::move(next);
    return *next_;
}

std::unique_ptr<Command> CommandHandler::handle(
    const std::vector<std::string>& tokens) const {
    std::unique_ptr<Command> command = tryCreate(tokens);
    if (command != nullptr) {
        return command;
    }
    if (next_ == nullptr) {
        throw UnknownCommandError(joinTokens(tokens));
    }
    return next_->handle(tokens);
}

bool CommandHandler::starts(const std::vector<std::string>& tokens,
                            const std::string& first, const std::string& second) {
    if (tokens.empty() || lower(tokens[0]) != first) {
        return false;
    }
    return second.empty() || (tokens.size() >= 2 && lower(tokens[1]) == second);
}

void CommandHandler::requireCount(const std::vector<std::string>& tokens,
                                  std::size_t count, const std::string& usage) {
    if (tokens.size() != count) {
        throw CommandSyntaxError(usage, "expected " + std::to_string(count - 2) +
                                            " argument(s), got " +
                                            std::to_string(tokens.size() - 2));
    }
}

int CommandHandler::requireId(const std::string& token, const std::string& usage) {
    int id;
    if (!parseInteger(token, id) || id <= 0) {
        throw CommandSyntaxError(usage, "'" + token + "' is not a positive integer ID");
    }
    return id;
}

std::unique_ptr<Command> ProductCommandHandler::tryCreate(
    const std::vector<std::string>& tokens) const {
    if (starts(tokens, "add", "product")) {
        const std::string usage =
            "add product <type> \"<name>\" <price> <quantity> <weight>";
        requireCount(tokens, 7, usage);
        Price price;
        Weight weight(0.0);
        int quantity;
        if (tokens[3].empty()) {
            throw CommandSyntaxError(usage, "name cannot be empty");
        }
        if (!parsePrice(tokens[4], price)) {
            throw CommandSyntaxError(usage, "'" + tokens[4] + "' is not a price in rubles");
        }
        if (!parseInteger(tokens[5], quantity) || quantity < 0) {
            throw CommandSyntaxError(usage, "'" + tokens[5] + "' is not a quantity");
        }
        if (!parseWeight(tokens[6], weight)) {
            throw CommandSyntaxError(usage, "'" + tokens[6] + "' is not a weight in kg");
        }
        return std::make_unique<AddProductCommand>(tokens[2], tokens[3], price,
                                                   Quantity(quantity), weight);
    }
    if (starts(tokens, "remove", "product")) {
        const std::string usage = "remove product <id>";
        requireCount(tokens, 3, usage);
        return std::make_unique<RemoveProductCommand>(requireId(tokens[2], usage));
    }
    if (starts(tokens, "set", "price") || starts(tokens, "change", "price")) {
        const std::string usage = lower(tokens[0]) + " price <id> <price>";
        requireCount(tokens, 4, usage);
        const int id = requireId(tokens[2], usage);
        Price price;
        if (!parsePrice(tokens[3], price)) {
            throw CommandSyntaxError(usage, "'" + tokens[3] + "' is not a price in rubles");
        }
        return std::make_unique<SetPriceCommand>(id, price);
    }
    if (starts(tokens, "change", "stock")) {
        const std::string usage = "change stock <id> <delta>";
        requireCount(tokens, 4, usage);
        const int id = requireId(tokens[2], usage);
        int delta;
        if (!parseInteger(tokens[3], delta)) {
            throw CommandSyntaxError(usage, "'" + tokens[3] + "' is not an integer delta");
        }
        return std::make_unique<ChangeStockCommand>(id, delta);
    }
    if (starts(tokens, "transfer", "product")) {
        const std::string usage = "transfer product <id>";
        requireCount(tokens, 3, usage);
        return std::make_unique<TransferProductCommand>(requireId(tokens[2], usage));
    }
    if (starts(tokens, "use", "warehouse")) {
        const std::string usage = "use warehouse <1|2>";
        requireCount(tokens, 3, usage);
        if (tokens[2] != "1" && tokens[2] != "2") {
            throw CommandSyntaxError(usage, "warehouse must be 1 or 2");
        }
        return std::make_unique<UseWarehouseCommand>(tokens[2] == "1" ? 1 : 2);
    }
    if (starts(tokens, "copy", "warehouse")) {
        requireCount(tokens, 2, "copy warehouse");
        return std::make_unique<CopyWarehouseCommand>();
    }
    if (starts(tokens, "show", "warehouse")) {
        requireCount(tokens, 2, "show warehouse");
        return std::make_unique<ShowWarehouseCommand>();
    }
    if (starts(tokens, "show", "products")) {
        requireCount(tokens, 2, "show products");
        return std::make_unique<ShowProductsCommand>();
    }
    return nullptr;
}

std::unique_ptr<Command> OrderCommandHandler::tryCreate(
    const std::vector<std::string>& tokens) const {
    if (starts(tokens, "create", "order")) {
        const std::string usage =
            "create order \"<customer>\" \"<region>\" <id>:<qty> [...] "
            "<courier|post|pickup> [discount]";
        if (tokens.size() < 6) {
            throw CommandSyntaxError(usage, "customer, region, lines and delivery are required");
        }
        if (tokens[2].empty() || tokens[3].empty()) {
            throw CommandSyntaxError(usage, "customer and region cannot be empty");
        }
        // строки заказа идут подряд, после них способ доставки и необязательная акция
        std::vector<OrderLine> lines;
        std::size_t index = 4;
        OrderLine line{0, 0};
        while (index < tokens.size() && tokens[index].find(':') != std::string::npos) {
            if (!parseOrderLine(tokens[index], line)) {
                throw CommandSyntaxError(usage, "'" + tokens[index] +
                                                    "' is not <productId>:<quantity>");
            }
            lines.push_back(line);
            ++index;
        }
        if (lines.empty()) {
            throw CommandSyntaxError(usage, "at least one <id>:<qty> line is required");
        }
        if (index == tokens.size() || tokens.size() - index > 2) {
            throw CommandSyntaxError(usage, "delivery and optional discount must follow lines");
        }
        const std::string discount = index + 1 < tokens.size() ? tokens[index + 1] : "none";
        return std::make_unique<CreateOrderCommand>(tokens[2], tokens[3], lines,
                                                    tokens[index], discount);
    }
    if (starts(tokens, "confirm", "payment")) {
        const std::string usage = "confirm payment <orderId>";
        requireCount(tokens, 3, usage);
        return std::make_unique<ConfirmPaymentCommand>(requireId(tokens[2], usage));
    }
    if (starts(tokens, "ship", "order")) {
        const std::string usage = "ship order <orderId>";
        requireCount(tokens, 3, usage);
        return std::make_unique<ShipOrderCommand>(requireId(tokens[2], usage));
    }
    if (starts(tokens, "confirm", "delivery")) {
        const std::string usage = "confirm delivery <orderId>";
        requireCount(tokens, 3, usage);
        return std::make_unique<ConfirmDeliveryCommand>(requireId(tokens[2], usage));
    }
    if (starts(tokens, "cancel", "order")) {
        const std::string usage = "cancel order <orderId>";
        requireCount(tokens, 3, usage);
        return std::make_unique<CancelOrderCommand>(requireId(tokens[2], usage));
    }
    if (starts(tokens, "show", "orders")) {
        requireCount(tokens, 2, "show orders");
        return std::make_unique<ShowOrdersCommand>();
    }
    return nullptr;
}

std::unique_ptr<Command> InfoCommandHandler::tryCreate(
    const std::vector<std::string>& tokens) const {
    if (starts(tokens, "show", "statistics")) {
        requireCount(tokens, 2, "show statistics");
        return std::make_unique<ShowStatisticsCommand>();
    }
    if (starts(tokens, "status", "")) {
        if (tokens.size() != 1) {
            throw CommandSyntaxError("status", "status has no arguments");
        }
        return std::make_unique<ShowStatisticsCommand>();
    }
    if (starts(tokens, "show", "settings")) {
        requireCount(tokens, 2, "show settings");
        return std::make_unique<ShowSettingsCommand>();
    }
    if (starts(tokens, "open", "region") || starts(tokens, "close", "region")) {
        const bool open = lower(tokens[0]) == "open";
        const std::string usage = lower(tokens[0]) + " region \"<region>\"";
        requireCount(tokens, 3, usage);
        if (tokens[2].empty()) {
            throw CommandSyntaxError(usage, "region cannot be empty");
        }
        return std::make_unique<SetRegionCommand>(tokens[2], open);
    }
    if (starts(tokens, "help", "")) {
        if (tokens.size() != 1) {
            throw CommandSyntaxError("help", "help has no arguments");
        }
        return std::make_unique<HelpCommand>();
    }
    return nullptr;
}

std::unique_ptr<Command> LoggingCommandHandler::tryCreate(
    const std::vector<std::string>& tokens) const {
    if (starts(tokens, "set_logger", "")) {
        const std::string usage = "set_logger <console|null|file \"<name>\">";
        if (tokens.size() < 2 || tokens.size() > 3) {
            throw CommandSyntaxError(usage, "expected logger type and optional file name");
        }
        const std::string type = lower(tokens[1]);
        if (type != "console" && type != "null" && type != "file") {
            throw CommandSyntaxError(usage, "'" + tokens[1] + "' is not a logger type");
        }
        if ((type == "file") != (tokens.size() == 3)) {
            throw CommandSyntaxError(usage, type == "file" ? "file name is required"
                                                           : type + " has no arguments");
        }
        if (type == "file" && tokens[2].empty()) {
            throw CommandSyntaxError(usage, "file name cannot be empty");
        }
        return std::make_unique<SetLoggerCommand>(type, tokens.size() == 3 ? tokens[2] : "");
    }
    if (starts(tokens, "set_format", "")) {
        const std::string usage = "set_format <text|json|csv>";
        if (tokens.size() != 2) {
            throw CommandSyntaxError(usage, "expected 1 argument, got " +
                                                std::to_string(tokens.size() - 1));
        }
        const std::string type = lower(tokens[1]);
        if (type != "text" && type != "json" && type != "csv") {
            throw CommandSyntaxError(usage, "'" + tokens[1] + "' is not a log format");
        }
        return std::make_unique<SetFormatCommand>(type);
    }
    return nullptr;
}

std::unique_ptr<CommandHandler> makeCommandChain() {
    std::unique_ptr<CommandHandler> chain = std::make_unique<ProductCommandHandler>();
    chain->setNext(std::make_unique<OrderCommandHandler>())
        .setNext(std::make_unique<InfoCommandHandler>())
        .setNext(std::make_unique<LoggingCommandHandler>());
    return chain;
}
