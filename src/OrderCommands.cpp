#include "OrderCommands.h"

#include "Operators.h"
#include "ShopFacade.h"

#include <sstream>

CreateOrderCommand::CreateOrderCommand(const std::string& customer,
                                       const std::string& region,
                                       const std::vector<OrderLine>& lines,
                                       const std::string& delivery,
                                       const std::string& discount)
    : customer_(customer),
      region_(region),
      lines_(lines),
      delivery_(delivery),
      discount_(discount) {}

std::string CreateOrderCommand::execute(ShopFacade& shop) const {
    const int id = shop.createOrder(customer_, region_, lines_, delivery_, discount_);
    const Order* order = shop.getManager().findOrder(id);
    return "Created order " + std::to_string(id) + " (not paid)\n" +
           describeOrder(shop, *order);
}

std::string CreateOrderCommand::getName() const {
    return "create order";
}

OrderStatusCommand::OrderStatusCommand(int orderId) : orderId_(orderId) {}

std::string OrderStatusCommand::execute(ShopFacade& shop) const {
    apply(shop);
    const Order* order = shop.getManager().findOrder(orderId_);
    return "Order " + std::to_string(orderId_) + " is " + toString(order->getStatus()) +
           ".\n" + describeOrder(shop, *order);
}

void ConfirmPaymentCommand::apply(ShopFacade& shop) const {
    shop.confirmPayment(orderId_);
}

std::string ConfirmPaymentCommand::getName() const {
    return "confirm payment";
}

void ShipOrderCommand::apply(ShopFacade& shop) const {
    shop.shipOrder(orderId_);
}

std::string ShipOrderCommand::getName() const {
    return "ship order";
}

void ConfirmDeliveryCommand::apply(ShopFacade& shop) const {
    shop.confirmDelivery(orderId_);
}

std::string ConfirmDeliveryCommand::getName() const {
    return "confirm delivery";
}

void CancelOrderCommand::apply(ShopFacade& shop) const {
    shop.cancelOrder(orderId_);
}

std::string CancelOrderCommand::getName() const {
    return "cancel order";
}

std::string ShowOrdersCommand::execute(ShopFacade& shop) const {
    const std::vector<std::unique_ptr<Order>>& orders = shop.getManager().getOrders();
    if (orders.empty()) {
        return "No orders yet.";
    }
    std::string result;
    for (const std::unique_ptr<Order>& order : orders) {
        result += (result.empty() ? "" : "\n") + describeOrder(shop, *order);
    }
    return result;
}

std::string ShowOrdersCommand::getName() const {
    return "show orders";
}

std::string describeOrder(const ShopFacade& shop, const Order& order) {
    // строка собирается заранее, чтобы логи доставки не попали в ее середину
    std::ostringstream output;
    output << order;
    output << " | region=" << order.getRegion();
    for (const std::string& discount : order.getDiscounts()) {
        output << " | " << discount;
    }
    for (const std::shared_ptr<OrderItem>& item : order.getItems()) {
        output << "\n    product " << item->getProductId() << " | "
               << item->getType().getName() << " x" << item->getQuantity().getValue()
               << " | unit price " << item->getUnitPrice().toString()
               << " | weight " << item->getWeight().getValue();
    }
    output << "\n    reserved in warehouse 1: "
           << (shop.getMediator().findReservation(order.getId()) != nullptr ? "yes" : "no");
    return output.str();
}
