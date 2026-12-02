#pragma once

#include "Command.h"
#include "Price.h"
#include "Quantity.h"
#include "Weight.h"

#include <string>

class AddProductCommand : public Command {
public:
    AddProductCommand(const std::string& type, const std::string& name,
                      const Price& price, const Quantity& quantity, const Weight& weight);
    std::string execute(ShopFacade& shop) const override;
    std::string getName() const override;

private:
    std::string type_;
    std::string name_;
    Price price_;
    Quantity quantity_;
    Weight weight_;
};

class RemoveProductCommand : public Command {
public:
    explicit RemoveProductCommand(int productId);
    std::string execute(ShopFacade& shop) const override;
    std::string getName() const override;

private:
    int productId_;
};

class SetPriceCommand : public Command {
public:
    SetPriceCommand(int productId, const Price& price);
    std::string execute(ShopFacade& shop) const override;
    std::string getName() const override;

private:
    int productId_;
    Price price_;
};

class ChangeStockCommand : public Command {
public:
    ChangeStockCommand(int productId, int delta);
    std::string execute(ShopFacade& shop) const override;
    std::string getName() const override;

private:
    int productId_;
    int delta_;
};

class TransferProductCommand : public Command {
public:
    explicit TransferProductCommand(int productId);
    std::string execute(ShopFacade& shop) const override;
    std::string getName() const override;

private:
    int productId_;
};

class UseWarehouseCommand : public Command {
public:
    explicit UseWarehouseCommand(int number);
    std::string execute(ShopFacade& shop) const override;
    std::string getName() const override;

private:
    int number_;
};

class CopyWarehouseCommand : public Command {
public:
    std::string execute(ShopFacade& shop) const override;
    std::string getName() const override;
};

// остатки активного склада через operator<< и запись WAREHOUSE в журнал
class ShowWarehouseCommand : public Command {
public:
    std::string execute(ShopFacade& shop) const override;
    std::string getName() const override;
};

class ShowProductsCommand : public Command {
public:
    std::string execute(ShopFacade& shop) const override;
    std::string getName() const override;
};
