#include "InfoCommands.h"

#include "CourierDelivery.h"
#include "PostDelivery.h"
#include "ShopFacade.h"

#include <map>
#include <set>
#include <sstream>

namespace {
std::string join(const std::vector<std::string>& values) {
    std::string result;
    for (const std::string& value : values) {
        result += (result.empty() ? "" : ", ") + value;
    }
    return result;
}
}

std::string ShowStatisticsCommand::execute(ShopFacade& shop) const {
    const OrderManager& manager = shop.getManager();
    std::map<std::string, int> byStatus;
    std::set<std::string> customers;
    for (const std::unique_ptr<Order>& order : manager.getOrders()) {
        ++byStatus[toString(order->getStatus())];
        customers.insert(order->getCustomer());
    }
    std::ostringstream output;
    // все значения берутся у OrderManager, фасад их не пересчитывает
    output << "Turnover: " << manager.getTurnover().toString()
           << " RUB (paid orders minus refunds of cancelled paid orders)\n"
           << "Customers: " << manager.getCustomerCount()
           << " (unique customers who created orders)\n"
           << "Orders: " << manager.getOrders().size();
    for (const auto& status : byStatus) {
        output << " | " << status.first << " " << status.second;
    }
    output << "\nReserved units in warehouse 1: "
           << shop.getMediator().getReservedUnits()
           << " (pending and paid orders, written off on shipping)";
    for (const std::string& customer : customers) {
        output << "\n  " << customer << ": active orders "
               << manager.getActiveOrders(customer) << " of "
               << manager.getMaxActiveOrders()
               << " (not delivered and not cancelled)";
    }
    return output.str();
}

std::string ShowStatisticsCommand::getName() const {
    return "show statistics";
}

std::string ShowSettingsCommand::execute(ShopFacade& shop) const {
    std::ostringstream output;
    output << "Currency: RUB, stored in kopecks, input like 1000.00\n"
           << "Weight: kg per unit\n"
           << "Warehouse 1 (orders): " << shop.getWarehouse(1).getSize() << " / "
           << shop.getWarehouse(1).getMaxSize() << '\n'
           << "Warehouse 2: " << shop.getWarehouse(2).getSize() << " / "
           << shop.getWarehouse(2).getMaxSize() << '\n'
           << "Active warehouse: " << shop.getActiveNumber() << '\n'
           << "Active order limit per customer: " << shop.getManager().getMaxActiveOrders()
           << '\n'
           << "Product types: " << join(shop.getProductTypes()) << '\n'
           << "Delivery: courier " << CourierDelivery::getTariff().toString()
           << " up to " << CourierDelivery::getMaxWeight() << " kg, post "
           << PostDelivery::getTariff().toString() << " up to "
           << PostDelivery::getMaxWeight() << " kg, pickup 0.00\n"
           << "Courier and post regions: " << join(shop.getServedRegions()) << '\n'
           << "Discounts: none, " << join(shop.getDiscountNames())
           << " (percent 10%, cashback 5%, free delivery, gift mug)\n"
           << "Logging: " << shop.getLogger().getLoggerName() << ", format "
           << shop.getLogger().getFormatterName();
    return output.str();
}

std::string ShowSettingsCommand::getName() const {
    return "show settings";
}

SetRegionCommand::SetRegionCommand(const std::string& region, bool served)
    : region_(region), served_(served) {}

std::string SetRegionCommand::execute(ShopFacade& shop) const {
    shop.setRegionServed(region_, served_);
    return "Region " + region_ + (served_ ? " is served" : " is closed") +
           " for courier and post.";
}

std::string SetRegionCommand::getName() const {
    return served_ ? "open region" : "close region";
}

std::string HelpCommand::execute(ShopFacade&) const {
    return helpText();
}

std::string HelpCommand::getName() const {
    return "help";
}

const std::string& helpText() {
    static const std::string text =
        "Money is entered in rubles with up to 2 decimals (1000 or 1000.00).\n"
        "Weight is kg per unit. Text with spaces goes in double quotes.\n"
        "Products (active warehouse):\n"
        "  add product <type> \"<name>\" <price> <quantity> <weight>\n"
        "      type: smartphone laptop tshirt jacket milk bread\n"
        "  remove product <id>\n"
        "  set price <id> <price>\n"
        "  change stock <id> <delta>            delta is a signed integer\n"
        "  transfer product <id>                to the other warehouse\n"
        "  use warehouse <1|2>\n"
        "  copy warehouse                       active into the other one\n"
        "  show products\n"
        "  show warehouse                       stock line, also written to the log\n"
        "  change price <id> <price>            same as set price\n"
        "Orders (always from warehouse 1):\n"
        "  create order \"<customer>\" \"<region>\" <id>:<qty> [<id>:<qty> ...] "
        "<courier|post|pickup> [none|percent|cashback|free|gift]\n"
        "  confirm payment <orderId>\n"
        "  ship order <orderId>\n"
        "  confirm delivery <orderId>\n"
        "  cancel order <orderId>               before shipping only\n"
        "  show orders\n"
        "Information and settings:\n"
        "  show statistics (or status)\n"
        "  show settings\n"
        "  close region \"<region>\" / open region \"<region>\"\n"
        "  help\n"
        "  exit\n"
        "Logging (events USER ORDER PRICE WAREHOUSE ERROR):\n"
        "  set_logger console | null | file \"<name>\"   file is appended, closed on switch\n"
        "  set_format text | json | csv\n"
        "Errors: 'Unknown command' for unknown input, 'Invalid arguments' with usage\n"
        "for wrong arguments, 'Error' when the shop rejects the operation.\n"
        "After any error nothing is changed.";
    return text;
}
