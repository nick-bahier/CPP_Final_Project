#pragma once

#include "execution/order.hpp"
#include "core/bar.hpp"
#include <vector>
#include <ostream>

namespace cpp_final_project {

// ─── BacktestBroker ───────────────────────────────────────────────
// Simulates order execution with configurable slippage and commission
// slippage_bps: basis points added/subtracted from fill price
// commission_per_share: fixed cost per share traded

struct BacktestBroker {

    double slippage_bps        = 5.0;    // 5 basis points
    double commission_per_share = 0.005; // $0.005 per share

    Order fill(const Order& order, const Bar& bar) {
        Order filled = order;

        // Slippage = small adverse price move modeling the fact that
        // real orders don't fill exactly at the last close. Buys fill
        // a bit higher, sells a bit lower. bps / 10000 converts basis
        // points to a fraction (e.g. 5 bps = 0.0005).
        double slip  = bar.close * (slippage_bps / 10000.0);
        double price = order.is_buy()
            ? bar.close + slip
            : bar.close - slip;

        // Commission scales linearly with quantity in this simple model.
        double cost = order.quantity * commission_per_share;

        filled.fill_price  = price;
        filled.commission  = cost;
        filled.status      = OrderStatus::Filled;
        filled.timestamp   = bar.timestamp;

        filled_orders_.push_back(filled);
        total_commission_ += cost;
        fill_count_++;

        return filled;
    }

    double total_commission() const { return total_commission_; }
    size_t fill_count()       const { return fill_count_; }

    const std::vector<Order>& filled_orders() const {
        return filled_orders_;
    }

    void reset() {
        filled_orders_.clear();
        total_commission_ = 0.0;
        fill_count_       = 0;
    }

    friend std::ostream& operator<<(std::ostream& os,
                                    const BacktestBroker& b) {
        os << "[BacktestBroker] "
           << "fills: "       << b.fill_count_
           << " commission: " << b.total_commission_;
        return os;
    }

private:
    double             total_commission_ = 0.0;
    size_t             fill_count_       = 0;
    std::vector<Order> filled_orders_;
};

} // namespace cpp_final_project
