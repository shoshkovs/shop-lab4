#include "ProductCommands.h"

#include "ShopFacade.h"

#include <sstream>

AddProductCommand::AddProductCommand(const std::string& type, const std::string& name,
                                     const Price& price, const Quantity& quantity,
                                     const Weight& weight)
    : type_(type), name_(name), price_(price), quantity_(quantity), weight_(weight) {}

std::string AddProductCommand::execute(ShopFacade& shop) const {
    const int id = shop.addProduct(type_, name_, price_, quantity_, weight_);
    return "Added product " + std::to_string(id) + " to warehouse " +
           std::to_string(shop.getActiveNumber()) + ": " + shop.getProduct(id).getInfo();
}

std::string AddProductCommand::getName() const {
    return "add product";
}

RemoveProductCommand::RemoveProductCommand(int productId) : productId_(productId) {}

std::string RemoveProductCommand::execute(ShopFacade& shop) const {
    shop.removeProduct(productId_);
    return "Removed product " + std::to_string(productId_) + ".";
}

std::string RemoveProductCommand::getName() const {
    return "remove product";
}

SetPriceCommand::SetPriceCommand(int productId, const Price& price)
    : productId_(productId), price_(price) {}

std::string SetPriceCommand::execute(ShopFacade& shop) const {
    shop.setPrice(productId_, price_);
    return "Catalog price of product " + std::to_string(productId_) + " is " +
           price_.toString() + " RUB. Existing orders keep their price.";
}

std::string SetPriceCommand::getName() const {
    return "set price";
}

ChangeStockCommand::ChangeStockCommand(int productId, int delta)
    : productId_(productId), delta_(delta) {}

std::string ChangeStockCommand::execute(ShopFacade& shop) const {
    shop.changeStock(productId_, delta_);
    return "Updated: " + shop.getProduct(productId_).getInfo();
}

std::string ChangeStockCommand::getName() const {
    return "change stock";
}

TransferProductCommand::TransferProductCommand(int productId) : productId_(productId) {}

std::string TransferProductCommand::execute(ShopFacade& shop) const {
    const int from = shop.getActiveNumber();
    shop.transferProduct(productId_);
    return "Transferred product " + std::to_string(productId_) + " from warehouse " +
           std::to_string(from) + " to warehouse " + std::to_string(3 - from) + ".";
}

std::string TransferProductCommand::getName() const {
    return "transfer product";
}

UseWarehouseCommand::UseWarehouseCommand(int number) : number_(number) {}

std::string UseWarehouseCommand::execute(ShopFacade& shop) const {
    shop.useWarehouse(number_);
    return "Active warehouse: " + std::to_string(number_) + ".";
}

std::string UseWarehouseCommand::getName() const {
    return "use warehouse";
}

std::string CopyWarehouseCommand::execute(ShopFacade& shop) const {
    const int from = shop.getActiveNumber();
    shop.copyWarehouse();
    return "Warehouse " + std::to_string(from) + " copied to warehouse " +
           std::to_string(3 - from) + " (stock only, without reservations).";
}

std::string CopyWarehouseCommand::getName() const {
    return "copy warehouse";
}

std::string ShowProductsCommand::execute(ShopFacade& shop) const {
    const Warehouse& warehouse = shop.getActiveWarehouse();
    std::ostringstream output;
    output << "Warehouse " << shop.getActiveNumber() << ": " << warehouse.getSize()
           << " / " << warehouse.getMaxSize() << " positions";
    // обход через итератор из работы 1
    for (ConstWarehouseIterator iterator = warehouse.begin(); iterator != warehouse.end();
         ++iterator) {
        output << "\n  " << (*iterator).getInfo()
               << " | available=" << (*iterator).getAvailable();
    }
    return output.str();
}

std::string ShowProductsCommand::getName() const {
    return "show products";
}

std::string ShowWarehouseCommand::execute(ShopFacade& shop) const {
    return shop.describeWarehouse();
}

std::string ShowWarehouseCommand::getName() const {
    return "show warehouse";
}
