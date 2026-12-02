#include "ShopFacade.h"

#include "CashbackDiscount.h"
#include "Command.h"
#include "CommandErrors.h"
#include "CommandHandler.h"
#include "CourierDelivery.h"
#include "FreeDeliveryDiscount.h"
#include "GiftDiscount.h"
#include "InputParser.h"
#include "Operators.h"
#include "TraceLog.h"
#include "PercentDiscount.h"
#include "PickupDelivery.h"
#include "PostDelivery.h"

#include <algorithm>
#include <cctype>
#include <exception>
#include <limits>
#include <sstream>
#include <stdexcept>

namespace {
const std::vector<std::string> servedRegions = {"Saint Petersburg", "Moscow"};
const int giftId = 1000000;

std::string lower(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char letter) { return std::tolower(letter); });
    return text;
}

// текст ответа как в работе 3: тип ошибки виден по началу строки
std::string errorText(const std::exception& error) {
    if (dynamic_cast<const UnknownCommandError*>(&error) != nullptr ||
        dynamic_cast<const CommandSyntaxError*>(&error) != nullptr) {
        return error.what();
    }
    return std::string("Error: ") + error.what();
}

std::string trim(const std::string& text) {
    const std::size_t first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return "";
    }
    const std::size_t last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

template <typename Map>
std::vector<std::string> keys(const Map& map) {
    std::vector<std::string> result;
    for (const auto& entry : map) {
        result.push_back(entry.first);
    }
    return result;
}
}

ShopFacade::ShopFacade(int mainCapacity, int secondCapacity, int maxActiveOrders)
    : ShopFacade(mainCapacity, secondCapacity, maxActiveOrders,
                 std::make_shared<LoggingProxy>()) {}

ShopFacade::ShopFacade(int mainCapacity, int secondCapacity, int maxActiveOrders,
                       std::shared_ptr<LoggingProxy> logger)
    : logger_(logger != nullptr ? std::move(logger)
                                : throw std::invalid_argument("Logger is required")),
      priceManager_(logger_),
      errorHandler_(logger_),
      operatorName_("admin"),
      chain_(makeCommandChain()),
      main_(mainCapacity, "Main"),
      second_(secondCapacity, "Secondary"),
      activeNumber_(1),
      manager_(maxActiveOrders),
      mediator_(main_, manager_),
      courier_(std::make_shared<DeliveryProxy>(std::make_shared<CourierDelivery>(),
                                               servedRegions)),
      post_(std::make_shared<DeliveryProxy>(std::make_shared<PostDelivery>(),
                                            servedRegions)),
      nextProductId_(1) {
    factories_["smartphone"] = std::make_unique<SmartphoneFactory>();
    factories_["laptop"] = std::make_unique<LaptopFactory>();
    factories_["tshirt"] = std::make_unique<TShirtFactory>();
    factories_["jacket"] = std::make_unique<JacketFactory>();
    factories_["milk"] = std::make_unique<MilkFactory>();
    factories_["bread"] = std::make_unique<BreadFactory>();

    deliveries_["courier"] = courier_;
    deliveries_["pickup"] = std::make_shared<PickupDelivery>();
    deliveries_["post"] = post_;

    discounts_["percent"] = std::make_unique<PercentDiscount>(10);
    discounts_["cashback"] = std::make_unique<CashbackDiscount>(5);
    discounts_["free"] = std::make_unique<FreeDeliveryDiscount>();
    discounts_["gift"] = std::make_unique<GiftDiscount>(giftId, "Mug", Weight(0.3));

    // один журнал на все подсистемы
    main_.setLogger(logger_);
    second_.setLogger(logger_);
    manager_.setLogger(logger_);
}

ShopFacade::~ShopFacade() = default;

std::string ShopFacade::processInput(const std::string& line) {
    return processInput(*chain_, line);
}

std::string ShopFacade::processInput(const CommandHandler& chain, const std::string& line) {
    const std::string text = trim(line);
    std::unique_ptr<Command> command;
    try {
        const std::vector<std::string> tokens = tokenize(line);
        if (tokens.empty()) {
            return "";
        }
        // обработчик ввода только создает команду, выполняет ее фасад
        command = chain.handle(tokens);
    } catch (const std::exception& error) {
        logTo(logger_, LogLevel::Info, LogSource::User, text);
        errorHandler_.reportError("input", error.what());
        return errorText(error);
    }
    // команды самого журнала не пишутся как действие пользователя
    if (!command->isLoggingControl()) {
        logTo(logger_, LogLevel::Info, LogSource::User, text);
    }
    try {
        return execute(*command);
    } catch (const std::exception& error) {
        return errorText(error);
    }
}

std::string ShopFacade::execute(const Command& command) {
    TraceLog::log("FACADE", "execute", command.getName());
    try {
        return command.execute(*this);
    } catch (const std::exception& error) {
        // ошибка пишется один раз здесь, вызывающий только показывает текст
        errorHandler_.reportError(command.getName(), error.what());
        throw;
    }
}

void ShopFacade::setLogger(const std::string& type, const std::string& argument) {
    logger_->setLoggerFromString(type, argument);
}

void ShopFacade::setLogFormat(const std::string& type) {
    logger_->setFormatterFromString(type);
}

LoggingProxy& ShopFacade::getLogger() {
    return *logger_;
}

const LoggingProxy& ShopFacade::getLogger() const {
    return *logger_;
}

std::string ShopFacade::describeWarehouse() const {
    const Warehouse& warehouse = getActiveWarehouse();
    warehouse.reportStock();
    std::ostringstream output;
    output << warehouse;
    return output.str();
}

int ShopFacade::addProduct(const std::string& type, const std::string& name,
                           const Price& price, const Quantity& quantity,
                           const Weight& weight) {
    auto factory = factories_.find(lower(type));
    if (factory == factories_.end()) {
        throw std::invalid_argument("Unknown product type: " + type);
    }
    if (nextProductId_ == std::numeric_limits<int>::max()) {
        throw std::overflow_error("No free product IDs");
    }
    const int id = nextProductId_;
    active().addProduct(factory->second->createProduct(id, name, price, quantity, weight));
    // ID занимается только после успешного добавления
    ++nextProductId_;
    return id;
}

void ShopFacade::removeProduct(int productId) {
    if (!active().removeById(productId)) {
        throw std::invalid_argument("Product " + std::to_string(productId) +
                                    " not found in warehouse " +
                                    std::to_string(activeNumber_));
    }
}

void ShopFacade::setPrice(int productId, const Price& price) {
    priceManager_.changePrice(requireProduct(productId), price, operatorName_);
}

void ShopFacade::changeStock(int productId, int delta) {
    active().changeStock(requireProduct(productId), delta);
}

void ShopFacade::transferProduct(int productId) {
    requireProduct(productId).transferTo(other());
}

void ShopFacade::useWarehouse(int number) {
    if (number != 1 && number != 2) {
        throw std::invalid_argument("Warehouse number must be 1 or 2");
    }
    activeNumber_ = number;
}

void ShopFacade::copyWarehouse() {
    other() = active();
}

const Warehouse& ShopFacade::getActiveWarehouse() const {
    return activeNumber_ == 1 ? main_ : second_;
}

int ShopFacade::getActiveNumber() const {
    return activeNumber_;
}

const Product& ShopFacade::getProduct(int productId) const {
    const Product* product = getActiveWarehouse().findById(productId);
    if (product == nullptr) {
        throw std::invalid_argument("Product " + std::to_string(productId) +
                                    " not found in warehouse " +
                                    std::to_string(activeNumber_));
    }
    return *product;
}

int ShopFacade::createOrder(const std::string& customer, const std::string& region,
                            const std::vector<OrderLine>& lines,
                            const std::string& delivery, const std::string& discount) {
    auto foundDelivery = deliveries_.find(lower(delivery));
    if (foundDelivery == deliveries_.end()) {
        throw std::invalid_argument("Unknown delivery: " + delivery);
    }
    const Discount* selected = nullptr;
    if (lower(discount) != "none") {
        auto foundDiscount = discounts_.find(lower(discount));
        if (foundDiscount == discounts_.end()) {
            throw std::invalid_argument("Unknown discount: " + discount);
        }
        selected = foundDiscount->second.get();
    }
    return mediator_.placeOrder(customer, region, lines, foundDelivery->second, selected)
        .getId();
}

void ShopFacade::confirmPayment(int orderId) {
    mediator_.confirmPayment(orderId);
}

void ShopFacade::shipOrder(int orderId) {
    mediator_.shipOrder(orderId);
}

void ShopFacade::confirmDelivery(int orderId) {
    mediator_.confirmDelivery(orderId);
}

void ShopFacade::cancelOrder(int orderId) {
    mediator_.cancelOrder(orderId);
}

const OrderManager& ShopFacade::getManager() const {
    return manager_;
}

const OrderMediator& ShopFacade::getMediator() const {
    return mediator_;
}

void ShopFacade::setRegionServed(const std::string& region, bool served) {
    courier_->setRegionServed(region, served);
    post_->setRegionServed(region, served);
}

std::vector<std::string> ShopFacade::getProductTypes() const {
    return keys(factories_);
}

std::vector<std::string> ShopFacade::getDeliveryNames() const {
    return keys(deliveries_);
}

std::vector<std::string> ShopFacade::getDiscountNames() const {
    return keys(discounts_);
}

const std::vector<std::string>& ShopFacade::getServedRegions() const {
    return courier_->getRegions();
}

const Warehouse& ShopFacade::getWarehouse(int number) const {
    if (number != 1 && number != 2) {
        throw std::invalid_argument("Warehouse number must be 1 or 2");
    }
    return number == 1 ? main_ : second_;
}

Warehouse& ShopFacade::active() {
    return activeNumber_ == 1 ? main_ : second_;
}

Warehouse& ShopFacade::other() {
    return activeNumber_ == 1 ? second_ : main_;
}

Product& ShopFacade::requireProduct(int productId) {
    Product* product = active().findById(productId);
    if (product == nullptr) {
        throw std::invalid_argument("Product " + std::to_string(productId) +
                                    " not found in warehouse " +
                                    std::to_string(activeNumber_));
    }
    return *product;
}
