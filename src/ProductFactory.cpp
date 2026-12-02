#include "ProductFactory.h"

#include "Bread.h"
#include "Jacket.h"
#include "Laptop.h"
#include "TraceLog.h"
#include "Milk.h"
#include "Smartphone.h"
#include "TShirt.h"

std::unique_ptr<Product> SmartphoneFactory::createProduct(
    int id, const std::string& name, const Price& price,
    const Quantity& quantity, const Weight& weight) const {
    TraceLog::log("FACTORY", "create Smartphone", name);
    return std::make_unique<Smartphone>(
        id, name, price, quantity, weight);
}

std::unique_ptr<Product> LaptopFactory::createProduct(
    int id, const std::string& name, const Price& price,
    const Quantity& quantity, const Weight& weight) const {
    TraceLog::log("FACTORY", "create Laptop", name);
    return std::make_unique<Laptop>(
        id, name, price, quantity, weight);
}

std::unique_ptr<Product> TShirtFactory::createProduct(
    int id, const std::string& name, const Price& price,
    const Quantity& quantity, const Weight& weight) const {
    TraceLog::log("FACTORY", "create TShirt", name);
    return std::make_unique<TShirt>(
        id, name, price, quantity, weight);
}

std::unique_ptr<Product> JacketFactory::createProduct(
    int id, const std::string& name, const Price& price,
    const Quantity& quantity, const Weight& weight) const {
    TraceLog::log("FACTORY", "create Jacket", name);
    return std::make_unique<Jacket>(
        id, name, price, quantity, weight);
}

std::unique_ptr<Product> MilkFactory::createProduct(
    int id, const std::string& name, const Price& price,
    const Quantity& quantity, const Weight& weight) const {
    TraceLog::log("FACTORY", "create Milk", name);
    return std::make_unique<Milk>(
        id, name, price, quantity, weight);
}

std::unique_ptr<Product> BreadFactory::createProduct(
    int id, const std::string& name, const Price& price,
    const Quantity& quantity, const Weight& weight) const {
    TraceLog::log("FACTORY", "create Bread", name);
    return std::make_unique<Bread>(
        id, name, price, quantity, weight);
}
