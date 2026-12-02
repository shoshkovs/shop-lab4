#pragma once

#include "ILogger.h"
#include "Price.h"
#include "Product.h"

#include <memory>
#include <string>

// изменение цены каталога с записью старой и новой цены и автора
class PriceManager {
public:
    explicit PriceManager(std::shared_ptr<ILogger> logger = nullptr);

    void setLogger(std::shared_ptr<ILogger> logger);
    // product меняется: у него новая цена, заказы хранят свой снимок и не меняются
    void changePrice(Product& product, const Price& newPrice, const std::string& user);

private:
    std::shared_ptr<ILogger> logger_;
};
