#pragma once

#include "Command.h"

#include <memory>
#include <string>
#include <vector>

// звено цепочки: распознает свою группу команд или передает ввод дальше
class CommandHandler {
public:
    virtual ~CommandHandler() = default;

    CommandHandler& setNext(std::unique_ptr<CommandHandler> next);
    std::unique_ptr<Command> handle(const std::vector<std::string>& tokens) const;

protected:
    // nullptr значит команда не из этой группы
    virtual std::unique_ptr<Command> tryCreate(
        const std::vector<std::string>& tokens) const = 0;

    static bool starts(const std::vector<std::string>& tokens,
                       const std::string& first, const std::string& second);
    static void requireCount(const std::vector<std::string>& tokens,
                             std::size_t count, const std::string& usage);
    static int requireId(const std::string& token, const std::string& usage);

private:
    std::unique_ptr<CommandHandler> next_;
};

class ProductCommandHandler : public CommandHandler {
protected:
    std::unique_ptr<Command> tryCreate(
        const std::vector<std::string>& tokens) const override;
};

class OrderCommandHandler : public CommandHandler {
protected:
    std::unique_ptr<Command> tryCreate(
        const std::vector<std::string>& tokens) const override;
};

class InfoCommandHandler : public CommandHandler {
protected:
    std::unique_ptr<Command> tryCreate(
        const std::vector<std::string>& tokens) const override;
};

// set_logger <console|file|null> и set_format <text|json|csv>
class LoggingCommandHandler : public CommandHandler {
protected:
    std::unique_ptr<Command> tryCreate(
        const std::vector<std::string>& tokens) const override;
};

std::unique_ptr<CommandHandler> makeCommandChain();
