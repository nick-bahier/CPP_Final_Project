#pragma once

#include "core/types.hpp"
#include "core/bar.hpp"
#include "execution/order.hpp"
#include <map>
#include <ostream>

namespace cpp_final_project {

struct Position {
    Symbol symbol;
    double quantity      = 0.0;
    double avg_cost      = 0.0;
    double realized_pnl  = 0.0;

    double market_value(double price)    const { return quantity * price; }
    double unrealized_pnl(double price)  const { return quantity * (price - avg_cost); }
    double total_pnl(double price)       const { return realized_pnl + unrealized_pnl(price); }

    bool is_long()  const { return quantity > 0; }
    bool is_short() const { return quantity < 0; }
    bool is_flat()  const { return quantity == 0; }

    friend std::ostream& operator<<(std::ostream& os, const Position& p) {
        os << "[Position] " << p.symbol
           << " qty="      << p.quantity
           << " avg_cost=" << p.avg_cost
           << " realized=" << p.realized_pnl;
        return os;
    }
};

struct Portfolio {

    explicit Portfolio(double initial_cash = 100000.0)
        : cash_(initial_cash)
        , initial_cash_(initial_cash)
        , total_commission_(0.0)
    {}

    // Update cash + positions when a fill comes back from the broker.
    // Buy → cash goes down, position grows (and avg cost is re-weighted).
    // Sell → cash goes up, we book realized PnL on the closed quantity.
    void on_fill(const Order& order) {
        double cost = order.fill_price * order.quantity;

        if (order.is_buy()) {
            cash_ -= cost + order.commission;
            auto& pos = positions_[order.symbol];
            pos.symbol = order.symbol;

            if (pos.is_flat()) {
                // Opening a new position — avg cost is just the fill price.
                pos.avg_cost = order.fill_price;
                pos.quantity = order.quantity;
            } else {
                // Adding to an existing position — recompute the
                // weighted-average cost across old + new shares.
                double total_qty  = pos.quantity + order.quantity;
                double total_cost = pos.quantity * pos.avg_cost
                                  + order.quantity * order.fill_price;
                pos.avg_cost = total_cost / total_qty;
                pos.quantity = total_qty;
            }
        } else {
            cash_ += cost - order.commission;
            auto& pos = positions_[order.symbol];
            // PnL realized on a sell = (sell price − avg cost) × qty.
            pos.realized_pnl += order.quantity
                              * (order.fill_price - pos.avg_cost);
            pos.quantity -= order.quantity;

            // Once we're flat, drop the entry so positions() stays clean.
            if (pos.is_flat())
                positions_.erase(order.symbol);
        }

        total_commission_ += order.commission;
    }

    double equity(const std::map<Symbol, double>& prices) const {
        double total = cash_;
        for (const auto& [symbol, pos] : positions_) {
            auto it = prices.find(symbol);
            if (it != prices.end())
                total += pos.market_value(it->second);
        }
        return total;
    }

    double cash()             const { return cash_; }
    double initial_cash()     const { return initial_cash_; }
    double total_commission() const { return total_commission_; }

    bool has_position(const Symbol& s) const {
        return positions_.count(s) > 0;
    }

    const Position& position(const Symbol& s) const {
        return positions_.at(s);
    }

    const std::map<Symbol, Position>& positions() const {
        return positions_;
    }

    friend std::ostream& operator<<(std::ostream& os, const Portfolio& p) {
        os << "[Portfolio] "
           << "cash=$"        << p.cash_
           << " positions: "  << p.positions_.size()
           << " commission=$" << p.total_commission_;
        return os;
    }

private:
    double                    cash_;
    double                    initial_cash_;
    double                    total_commission_;
    std::map<Symbol, Position> positions_;
};

} // namespace cpp_final_project
