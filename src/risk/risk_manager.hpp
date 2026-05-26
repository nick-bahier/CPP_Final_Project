#pragma once

#include "core/types.hpp"
#include "execution/order.hpp"
#include "portfolio/portfolio.hpp"
#include <ostream>
#include <iostream>

namespace cpp_final_project {

// Sits between the strategy and the broker. Every order has to pass
// the checks here before it gets sent — this is where we enforce
// position limits, cash buffers, and order size caps.
struct RiskManager {

    // Configurable limits — easy to tweak per backtest run.
    double max_position_pct = 0.20;   // max 20% in one position
    double max_notional     = 50000.0; // max $50k per order
    size_t max_positions    = 5;       // max 5 open at once
    double min_cash_buffer  = 1000.0;  // always keep $1k cash

    // Run every check in order; bail out on the first failure.
    // Returns the (possibly rejected) order for the caller to inspect.
    Order check(const Order& order, const Portfolio& portfolio) {
        if (!has_sufficient_cash(order, portfolio)) {
            orders_rejected_++;
            return reject(order, "Insufficient cash");
        }
        if (order.quantity * order.fill_price > max_notional) {
            orders_rejected_++;
            return reject(order, "Order too large");
        }
        // Only enforce the "max positions" cap when this would be a NEW
        // position — adding to an existing one is fine.
        if (order.is_buy() &&
            !portfolio.has_position(order.symbol) &&
            portfolio.positions().size() >= max_positions) {
            orders_rejected_++;
            return reject(order, "Max positions reached");
        }
        if (!position_size_ok(order, portfolio)) {
            orders_rejected_++;
            return reject(order, "Position too large");
        }
        orders_approved_++;
        return order;
    }

    size_t orders_approved() const { return orders_approved_; }
    size_t orders_rejected() const { return orders_rejected_; }

    friend std::ostream& operator<<(std::ostream& os,
                                    const RiskManager& r) {
        os << "[RiskManager] "
           << "approved=" << r.orders_approved_
           << " rejected=" << r.orders_rejected_;
        return os;
    }

private:
    size_t orders_approved_ = 0;
    size_t orders_rejected_ = 0;

    bool has_sufficient_cash(const Order& o,
                             const Portfolio& p) const {
        if (!o.is_buy()) return true;
        double cost = o.quantity * o.fill_price;
        return p.cash() - cost >= min_cash_buffer;
    }

    bool position_size_ok(const Order& o,
                          const Portfolio& p) const {
        if (!o.is_buy()) return true;
        double order_value = o.quantity * o.fill_price;
        return (order_value / p.cash()) <= max_position_pct;
    }

    Order reject(Order o, const std::string& reason) const {
        o.status = OrderStatus::Rejected;
        std::cout << "[RiskManager] REJECTED: "
                  << reason << " — " << o << "\n";
        return o;
    }
};

} // namespace cpp_final_project
