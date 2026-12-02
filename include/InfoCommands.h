#pragma once

#include "Command.h"

#include <string>

class ShowStatisticsCommand : public Command {
public:
    std::string execute(ShopFacade& shop) const override;
    std::string getName() const override;
};

class ShowSettingsCommand : public Command {
public:
    std::string execute(ShopFacade& shop) const override;
    std::string getName() const override;
};

class SetRegionCommand : public Command {
public:
    SetRegionCommand(const std::string& region, bool served);
    std::string execute(ShopFacade& shop) const override;
    std::string getName() const override;

private:
    std::string region_;
    bool served_;
};

class HelpCommand : public Command {
public:
    std::string execute(ShopFacade& shop) const override;
    std::string getName() const override;
};

const std::string& helpText();
