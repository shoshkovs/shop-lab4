#include "PriceManager.h"

PriceManager::PriceManager(std::shared_ptr<ILogger> logger) : logger_(std::move(logger)) {}

void PriceManager::setLogger(std::shared_ptr<ILogger> logger) {
    logger_ = std::move(logger);
}

void PriceManager::changePrice(Product& product, const Price& newPrice,
                               const std::string& user) {
    const Price oldPrice = product.getPrice();
    product.setPrice(newPrice);
    logTo(logger_, LogLevel::Info, LogSource::Price,
          "price change: " + product.getName() + " (id " + std::to_string(product.getId()) +
              ") old=" + oldPrice.toString() + " new=" + newPrice.toString() +
              " (user: " + user + ")");
}
