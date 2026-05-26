#pragma once

#include "core/types.hpp"
#include <ostream>
#include <chrono>

namespace cpp_final_project {

enum class OrderSide   { Buy, Sell };
enum class OrderType   { Market, Limit };
enum class OrderStatus { Pending, Filled, Cancelled, Rejected };

struct Order {
    size_t      id;
    Symbol      symbol;
    OrderSide   side;
    OrderType   type;
    double      quantity;
    double      limit_price;
    OrderStatus status;
    double      fill_price;
    double      commission;
    Timestamp   timestamp;

    bool is_buy()    const { return side == OrderSide::Buy; }
    bool is_sell()   const { return side == OrderSide::Sell; }
    bool is_filled() const { return status == OrderStatus::Filled; }
    double notional() const { return quantity * fill_price; }

    friend std::ostream& operator<<(std::ostream& os, const Order& o) {
        os << "[Order #" << o.id << "] "
           << o.symbol << " | "
           << (o.side == OrderSide::Buy ? "BUY" : "SELL")
           << " " << o.quantity << " @ ";
        if (o.status == OrderStatus::Filled)
            os << o.fill_price;
        else
            os << "PENDING";
        os << " | commission: " << o.commission;
        return os;
    }
};

inline size_t next_order_id() {
    static size_t id = 0;
    return ++id;
}

inline Order make_buy(const Symbol& symbol, double quantity) {
    return Order{ next_order_id(), symbol,
        OrderSide::Buy, OrderType::Market,
        quantity, 0.0, OrderStatus::Pending,
        0.0, 0.0, std::chrono::system_clock::now() };
}

inline Order make_sell(const Symbol& symbol, double quantity) {
    return Order{ next_order_id(), symbol,
        OrderSide::Sell, OrderType::Market,
        quantity, 0.0, OrderStatus::Pending,
        0.0, 0.0, std::chrono::system_clock::now() };
}

} // namespace cpp_final_project
