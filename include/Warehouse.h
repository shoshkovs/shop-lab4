#pragma once

#include "ConstWarehouseIterator.h"
#include "ILogger.h"
#include "Price.h"
#include "Product.h"
#include "WarehouseIterator.h"

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

class Warehouse {
public:
    // имя нужно журналу: warehouse Main: received 3 units of Milk
    explicit Warehouse(int maxSize, const std::string& name = "");
    // копия получает имя и журнал оригинала
    // присваивание заменяет только товары, имя и журнал склада-приемника остаются
    Warehouse(const Warehouse& other);
    Warehouse& operator=(const Warehouse& other);
    Warehouse(Warehouse&& other) noexcept;
    Warehouse& operator=(Warehouse&& other) noexcept;
    ~Warehouse();

    void addProduct(std::unique_ptr<Product> product);
    bool removeById(int id);
    bool removeByIndex(std::size_t index);

    Product* findById(int id);
    const Product* findById(int id) const;
    std::vector<Product*> findByCategory(const std::string& category);
    std::vector<const Product*> findByCategory(
        const std::string& category) const;
    std::vector<Product*> findByPrice(const Price& price);
    std::vector<const Product*> findByPrice(const Price& price) const;

    // операции склада с записью в журнал
    // товар должен лежать на этом складе, иначе logic_error
    void changeStock(Product& product, int delta);
    void shipReserved(int id, int amount, int orderId);
    void reportStock() const;

    void setLogger(std::shared_ptr<ILogger> logger);
    const std::string& getName() const;
    // Smartphone=1, Milk=10 (reserved 2) или empty
    std::string getStockSummary() const;

    std::size_t getSize() const;
    std::size_t getMaxSize() const;
    bool hasReservations() const;

    WarehouseIterator begin();
    WarehouseIterator end();
    ConstWarehouseIterator begin() const;
    ConstWarehouseIterator end() const;

private:
    void transferProduct(int id, Warehouse& other);
    void updateOwners();
    void log(const std::string& message, LogLevel level = LogLevel::Info) const;
    static void requireNoReserve(const Product& product,
                                 const std::string& operation);

    std::vector<std::unique_ptr<Product>> products_;
    std::size_t maxSize_;
    std::size_t currentSize_;
    std::string name_;
    std::shared_ptr<ILogger> logger_;

    friend class Product;
};
