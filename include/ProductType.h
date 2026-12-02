#pragma once

#include "Weight.h"

#include <cstddef>
#include <memory>
#include <string>
#include <unordered_map>

class Product;

// легковес: неизменяемые общие данные товара для строк заказов
class ProductType {
public:
    ProductType(const std::string& name,
                const std::string& category,
                const Weight& unitWeight);

    static std::shared_ptr<ProductType> getType(const std::string& name,
                                                const std::string& category,
                                                const Weight& unitWeight);
    static std::shared_ptr<ProductType> getType(const Product& product);
    static std::size_t getPoolSize();

    const std::string& getName() const;
    const std::string& getCategory() const;
    const Weight& getUnitWeight() const;

private:
    static std::string makeKey(const std::string& name,
                               const std::string& category,
                               const Weight& unitWeight);
    static std::unordered_map<std::string, std::shared_ptr<ProductType>> pool_;

    std::string name_;
    std::string category_;
    Weight unitWeight_;
};
