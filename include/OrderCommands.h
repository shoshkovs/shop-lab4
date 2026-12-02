#pragma once

#include "Command.h"
#include "OrderMediator.h"

#include <string>
#include <vector>

class CreateOrderCommand : public Command {
public:
    CreateOrderCommand(const std::string& customer, const std::string& region,
                       const std::vector<OrderLine>& lines,
                       const std::string& delivery, const std::string& discount);
    std::string execute(ShopFacade& shop) const override;
    std::string getName() const override;

private:
    std::string customer_;
    std::string region_;
    std::vector<OrderLine> lines_;
    std::string delivery_;
    std::string discount_;
};

// общая часть команд смены статуса: выполнить действие и показать заказ
class OrderStatusCommand : public Command {
public:
    explicit OrderStatusCommand(int orderId);
    std::string execute(ShopFacade& shop) const override;

protected:
    virtual void apply(ShopFacade& shop) const = 0;
    int orderId_;
};

class ConfirmPaymentCommand : public OrderStatusCommand {
public:
    using OrderStatusCommand::OrderStatusCommand;
    std::string getName() const override;

protected:
    void apply(ShopFacade& shop) const override;
};

class ShipOrderCommand : public OrderStatusCommand {
public:
    using OrderStatusCommand::OrderStatusCommand;
    std::string getName() const override;

protected:
    void apply(ShopFacade& shop) const override;
};

class ConfirmDeliveryCommand : public OrderStatusCommand {
public:
    using OrderStatusCommand::OrderStatusCommand;
    std::string getName() const override;

protected:
    void apply(ShopFacade& shop) const override;
};

class CancelOrderCommand : public OrderStatusCommand {
public:
    using OrderStatusCommand::OrderStatusCommand;
    std::string getName() const override;

protected:
    void apply(ShopFacade& shop) const override;
};

class ShowOrdersCommand : public Command {
public:
    std::string execute(ShopFacade& shop) const override;
    std::string getName() const override;
};

std::string describeOrder(const ShopFacade& shop, const Order& order);
