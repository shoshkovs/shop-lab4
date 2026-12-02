#include "ProductType.h"

#include "Product.h"

#include <sstream>
#include <stdexcept>

std::unordered_map<std::string, std::shared_ptr<ProductType>> ProductType::pool_;

ProductType::ProductType(const std::string& name,
                         const std::string& category,
                         const Weight& unitWeight)
    : name_(name), category_(category), unitWeight_(unitWeight) {
    if (name.empty() || category.empty()) {
        throw std::invalid_argument("Name and category cannot be empty");
    }
}

std::shared_ptr<ProductType> ProductType::getType(const std::string& name,
                                                  const std::string& category,
                                                  const Weight& unitWeight) {
    const std::string key = makeKey(name, category, unitWeight);
    auto found = pool_.find(key);
    if (found != pool_.end()) {
        // общий объект уже есть, новый не создаем
        return found->second;
    }
    std::shared_ptr<ProductType> type =
        std::make_shared<ProductType>(name, category, unitWeight);
    pool_[key] = type;
    return type;
}

std::shared_ptr<ProductType> ProductType::getType(const Product& product) {
    return getType(product.getName(), product.getCategory(), product.getWeight());
}

std::size_t ProductType::getPoolSize() {
    return pool_.size();
}

const std::string& ProductType::getName() const {
    return name_;
}

const std::string& ProductType::getCategory() const {
    return category_;
}

const Weight& ProductType::getUnitWeight() const {
    return unitWeight_;
}

std::string ProductType::makeKey(const std::string& name,
                                 const std::string& category,
                                 const Weight& unitWeight) {
    // одинаковое имя с другим весом это уже другой вид
    std::ostringstream key;
    key.precision(17);
    key << name << '\n' << category << '\n' << unitWeight.getValue();
    return key.str();
}
