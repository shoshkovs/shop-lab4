#include "Warehouse.h"

#include "Operators.h"
#include "TraceLog.h"

#include <stdexcept>
#include <utility>

Warehouse::Warehouse(int maxSize, const std::string& name)
    : maxSize_(0), currentSize_(0), name_(name) {
    if (maxSize <= 0) {
        throw std::invalid_argument("Warehouse size must be positive");
    }
    maxSize_ = static_cast<std::size_t>(maxSize);
}

Warehouse::Warehouse(const Warehouse& other)
    : maxSize_(other.maxSize_),
      currentSize_(other.currentSize_),
      name_(other.name_),
      logger_(other.logger_) {
    for (const std::unique_ptr<Product>& product : other.products_) {
        // создаем отдельный товар, иначе копия будет менять оригинал
        products_.push_back(product->clone());
    }
    // у новых товаров теперь другой склад, обновляем ссылки на него
    updateOwners();
    TraceLog::log("WAREHOUSE", "copy constructor", "success");
}

Warehouse& Warehouse::operator=(const Warehouse& other) {
    if (this == &other) {
        return *this;
    }
    // замена содержимого удалила бы товары, под которые есть активные заказы
    if (hasReservations()) {
        throw std::logic_error("Cannot replace warehouse with active reservations");
    }

    std::vector<std::unique_ptr<Product>> copies;
    for (const std::unique_ptr<Product>& product : other.products_) {
        copies.push_back(product->clone());
    }
    products_ = std::move(copies);
    maxSize_ = other.maxSize_;
    currentSize_ = other.currentSize_;
    updateOwners();
    TraceLog::log("WAREHOUSE", "copy assignment", "success");
    log("replaced by copy of " + (other.name_.empty() ? std::string("warehouse") : other.name_) +
        ", " + std::to_string(currentSize_) + " position(s), stock " + getStockSummary());
    return *this;
}

Warehouse::Warehouse(Warehouse&& other) noexcept
    : products_(std::move(other.products_)),
      maxSize_(other.maxSize_),
      currentSize_(other.currentSize_),
      name_(std::move(other.name_)),
      logger_(std::move(other.logger_)) {
    other.currentSize_ = 0;
    updateOwners();
    TraceLog::log("WAREHOUSE", "move constructor", "success");
}

Warehouse& Warehouse::operator=(Warehouse&& other) noexcept {
    if (this == &other) {
        return *this;
    }
    products_ = std::move(other.products_);
    maxSize_ = other.maxSize_;
    currentSize_ = other.currentSize_;
    other.currentSize_ = 0;
    updateOwners();
    TraceLog::log("WAREHOUSE", "move assignment", "success");
    return *this;
}

Warehouse::~Warehouse() = default;

void Warehouse::addProduct(std::unique_ptr<Product> product) {
    if (product == nullptr) {
        throw std::invalid_argument("Product cannot be null");
    }
    if (currentSize_ >= maxSize_) {
        throw std::overflow_error("Warehouse is full");
    }
    if (findById(product->getId()) != nullptr) {
        throw std::invalid_argument("Product ID already exists");
    }
    product->setWarehouse(this);
    TraceLog::log("WAREHOUSE", "add", product->getName());
    products_.push_back(std::move(product));
    ++currentSize_;
    const Product& added = *products_.back();
    log("received " + std::to_string(added.getQuantity().getValue()) + " units of " +
        added.getName() + ", stock=" + std::to_string(added.getQuantity().getValue()) +
        " | " + toLogString(added));
}

bool Warehouse::removeById(int id) {
    for (std::size_t index = 0; index < products_.size(); ++index) {
        if (products_[index]->getId() == id) {
            requireNoReserve(*products_[index], "remove");
            products_[index]->setWarehouse(nullptr);
            TraceLog::log("WAREHOUSE", "remove by id", std::to_string(id));
            log("written off " + std::to_string(products_[index]->getQuantity().getValue()) +
                " units of " + products_[index]->getName() + ", product " +
                std::to_string(id) + " removed");
            products_.erase(products_.begin() + static_cast<std::ptrdiff_t>(index));
            --currentSize_;
            return true;
        }
    }
    return false;
}

bool Warehouse::removeByIndex(std::size_t index) {
    if (index >= products_.size()) {
        throw std::out_of_range("Product index is out of range");
    }
    requireNoReserve(*products_[index], "remove");
    products_[index]->setWarehouse(nullptr);
    TraceLog::log("WAREHOUSE", "remove by index", std::to_string(index));
    products_.erase(products_.begin() + static_cast<std::ptrdiff_t>(index));
    --currentSize_;
    return true;
}

Product* Warehouse::findById(int id) {
    for (const std::unique_ptr<Product>& product : products_) {
        if (product->getId() == id) {
            TraceLog::log("WAREHOUSE", "find by id", "found");
            return product.get();
        }
    }
    TraceLog::log("WAREHOUSE", "find by id", "not found");
    return nullptr;
}

const Product* Warehouse::findById(int id) const {
    for (const std::unique_ptr<Product>& product : products_) {
        if (product->getId() == id) {
            TraceLog::log("WAREHOUSE", "find by id", "found");
            return product.get();
        }
    }
    TraceLog::log("WAREHOUSE", "find by id", "not found");
    return nullptr;
}

std::vector<Product*> Warehouse::findByCategory(const std::string& category) {
    std::vector<Product*> result;
    for (const std::unique_ptr<Product>& product : products_) {
        if (product->getCategory() == category) {
            result.push_back(product.get());
        }
    }
    TraceLog::log("WAREHOUSE", "find by category",
                      std::to_string(result.size()));
    return result;
}

std::vector<const Product*> Warehouse::findByCategory(
    const std::string& category) const {
    std::vector<const Product*> result;
    for (const std::unique_ptr<Product>& product : products_) {
        if (product->getCategory() == category) {
            result.push_back(product.get());
        }
    }
    TraceLog::log("WAREHOUSE", "find by category",
                      std::to_string(result.size()));
    return result;
}

std::vector<Product*> Warehouse::findByPrice(const Price& price) {
    std::vector<Product*> result;
    for (const std::unique_ptr<Product>& product : products_) {
        if (product->getPrice().getValue() == price.getValue()) {
            result.push_back(product.get());
        }
    }
    TraceLog::log("WAREHOUSE", "find by price",
                      std::to_string(result.size()));
    return result;
}

std::vector<const Product*> Warehouse::findByPrice(const Price& price) const {
    std::vector<const Product*> result;
    for (const std::unique_ptr<Product>& product : products_) {
        if (product->getPrice().getValue() == price.getValue()) {
            result.push_back(product.get());
        }
    }
    TraceLog::log("WAREHOUSE", "find by price",
                      std::to_string(result.size()));
    return result;
}

void Warehouse::changeStock(Product& product, int delta) {
    if (product.warehouse_ != this) {
        throw std::logic_error("Product is not stored in this warehouse");
    }
    // проверку резерва делает товар, при отказе журнал не пишется
    product.changeQuantity(delta);
    if (delta != 0) {
        log(std::string(delta > 0 ? "received " : "written off ") +
            std::to_string(delta > 0 ? delta : -static_cast<long long>(delta)) +
            " units of " + product.getName() +
            ", stock=" + std::to_string(product.getQuantity().getValue()));
    }
}

void Warehouse::shipReserved(int id, int amount, int orderId) {
    Product* product = findById(id);
    if (product == nullptr) {
        throw std::invalid_argument("Product " + std::to_string(id) + " not found");
    }
    product->writeOffReserved(amount);
    log("shipped " + std::to_string(amount) + " units of " + product->getName() +
        " for order #" + std::to_string(orderId) +
        ", stock=" + std::to_string(product->getQuantity().getValue()));
}

void Warehouse::reportStock() const {
    // текст строится только если журнал включен
    if (isLogging(logger_)) {
        logTo(logger_, LogLevel::Info, LogSource::Warehouse, toLogString(*this));
    }
}

void Warehouse::setLogger(std::shared_ptr<ILogger> logger) {
    logger_ = std::move(logger);
}

const std::string& Warehouse::getName() const {
    return name_;
}

std::string Warehouse::getStockSummary() const {
    if (products_.empty()) {
        return "empty";
    }
    std::string result;
    for (const std::unique_ptr<Product>& product : products_) {
        result += (result.empty() ? "" : ", ") + product->getName() + "=" +
                  std::to_string(product->getQuantity().getValue());
        if (product->getReserved().getValue() > 0) {
            result += " (reserved " + std::to_string(product->getReserved().getValue()) + ")";
        }
    }
    return result;
}

std::size_t Warehouse::getSize() const {
    return currentSize_;
}

std::size_t Warehouse::getMaxSize() const {
    return maxSize_;
}

bool Warehouse::hasReservations() const {
    for (const std::unique_ptr<Product>& product : products_) {
        if (product->getReserved().getValue() > 0) {
            return true;
        }
    }
    return false;
}

WarehouseIterator Warehouse::begin() {
    return WarehouseIterator(products_.begin(), products_.end());
}

WarehouseIterator Warehouse::end() {
    return WarehouseIterator(products_.end(), products_.end());
}

ConstWarehouseIterator Warehouse::begin() const {
    return ConstWarehouseIterator(products_.begin(), products_.end());
}

ConstWarehouseIterator Warehouse::end() const {
    return ConstWarehouseIterator(products_.end(), products_.end());
}

void Warehouse::transferProduct(int id, Warehouse& other) {
    if (this == &other) {
        throw std::invalid_argument("Warehouses must be different");
    }
    if (other.currentSize_ >= other.maxSize_) {
        throw std::overflow_error("Target warehouse is full");
    }
    if (other.findById(id) != nullptr) {
        throw std::invalid_argument("Product ID already exists in target");
    }

    for (std::size_t index = 0; index < products_.size(); ++index) {
        if (products_[index]->getId() == id) {
            requireNoReserve(*products_[index], "transfer");
            std::unique_ptr<Product> product = std::move(products_[index]);
            products_.erase(products_.begin() + static_cast<std::ptrdiff_t>(index));
            --currentSize_;
            product->setWarehouse(&other);
            const std::string moved = std::to_string(product->getQuantity().getValue()) +
                                      " units of " + product->getName();
            other.products_.push_back(std::move(product));
            ++other.currentSize_;
            log("moved " + moved + " to " +
                (other.name_.empty() ? std::string("other warehouse") : other.name_));
            return;
        }
    }
    throw std::logic_error("Product is not stored in this warehouse");
}

void Warehouse::updateOwners() {
    for (const std::unique_ptr<Product>& product : products_) {
        product->setWarehouse(this);
    }
}

void Warehouse::log(const std::string& message, LogLevel level) const {
    if (isLogging(logger_)) {
        logTo(logger_, level, LogSource::Warehouse,
              "warehouse " + (name_.empty() ? std::string("-") : name_) + ": " + message);
    }
}

void Warehouse::requireNoReserve(const Product& product,
                                 const std::string& operation) {
    if (product.getReserved().getValue() > 0) {
        throw std::logic_error("Cannot " + operation + " product " +
                               std::to_string(product.getId()) + ": " +
                               std::to_string(product.getReserved().getValue()) +
                               " reserved by active orders");
    }
}
