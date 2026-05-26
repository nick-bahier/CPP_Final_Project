#include "portfolio/portfolio.hpp"
#include "execution/order.hpp"
#include <cassert>
#include <iostream>
#include <cmath>

using namespace cpp_final_project;

bool approx(double a, double b, double tol = 0.01) {
    return std::abs(a - b) < tol;
}

// ─── Portfolio Tests ──────────────────────────────────────────────

void test_portfolio_initial_cash() {
    Portfolio p(100000.0);
    assert(approx(p.cash(), 100000.0));
    assert(approx(p.initial_cash(), 100000.0));
    assert(p.positions().empty());
    std::cout << "PASS: test_portfolio_initial_cash\n";
}

void test_portfolio_buy_reduces_cash() {
    Portfolio p(100000.0);
    Order o = make_buy("AAPL", 100.0);
    o.fill_price  = 150.0;
    o.commission  = 0.5;
    o.status      = OrderStatus::Filled;

    p.on_fill(o);

    // Cash should be reduced by cost + commission
    double expected = 100000.0 - (150.0 * 100.0) - 0.5;
    assert(approx(p.cash(), expected));
    std::cout << "PASS: test_portfolio_buy_reduces_cash\n";
}

void test_portfolio_buy_creates_position() {
    Portfolio p(100000.0);
    Order o = make_buy("AAPL", 100.0);
    o.fill_price = 150.0;
    o.commission = 0.5;
    o.status     = OrderStatus::Filled;

    p.on_fill(o);

    assert(p.has_position("AAPL"));
    assert(approx(p.position("AAPL").quantity, 100.0));
    assert(approx(p.position("AAPL").avg_cost, 150.0));
    std::cout << "PASS: test_portfolio_buy_creates_position\n";
}

void test_portfolio_sell_removes_position() {
    Portfolio p(100000.0);

    // Buy first
    Order buy = make_buy("AAPL", 100.0);
    buy.fill_price = 150.0;
    buy.commission = 0.5;
    buy.status     = OrderStatus::Filled;
    p.on_fill(buy);

    // Then sell
    Order sell = make_sell("AAPL", 100.0);
    sell.fill_price = 160.0;
    sell.commission = 0.5;
    sell.status     = OrderStatus::Filled;
    p.on_fill(sell);

    // Position should be gone
    assert(!p.has_position("AAPL"));
    std::cout << "PASS: test_portfolio_sell_removes_position\n";
}

void test_portfolio_weighted_avg_cost() {
    Portfolio p(100000.0);

    // Buy 100 shares at $100
    Order o1 = make_buy("AAPL", 100.0);
    o1.fill_price = 100.0;
    o1.commission = 0.0;
    o1.status     = OrderStatus::Filled;
    p.on_fill(o1);

    // Buy 100 more at $200
    Order o2 = make_buy("AAPL", 100.0);
    o2.fill_price = 200.0;
    o2.commission = 0.0;
    o2.status     = OrderStatus::Filled;
    p.on_fill(o2);

    // Avg cost should be $150
    assert(approx(p.position("AAPL").avg_cost, 150.0));
    assert(approx(p.position("AAPL").quantity, 200.0));
    std::cout << "PASS: test_portfolio_weighted_avg_cost\n";
}

void test_portfolio_equity() {
    Portfolio p(100000.0);

    Order o = make_buy("AAPL", 100.0);
    o.fill_price = 150.0;
    o.commission = 0.0;
    o.status     = OrderStatus::Filled;
    p.on_fill(o);

    // Price goes up to 160
    std::map<Symbol, double> prices;
    prices["AAPL"] = 160.0;

    // Equity = cash + position value
    double cash     = 100000.0 - (150.0 * 100.0);
    double pos_val  = 100.0 * 160.0;
    double expected = cash + pos_val;

    assert(approx(p.equity(prices), expected));
    std::cout << "PASS: test_portfolio_equity\n";
}

void test_position_unrealized_pnl() {
    Position pos;
    pos.symbol       = "AAPL";
    pos.quantity     = 100.0;
    pos.avg_cost     = 150.0;
    pos.realized_pnl = 0.0;

    // Price went up to 160 — unrealized gain of $1000
    assert(approx(pos.unrealized_pnl(160.0), 1000.0));

    // Price went down to 140 — unrealized loss of $1000
    assert(approx(pos.unrealized_pnl(140.0), -1000.0));

    std::cout << "PASS: test_position_unrealized_pnl\n";
}

void test_position_flags() {
    Position pos;
    pos.quantity = 100.0;
    assert(pos.is_long());
    assert(!pos.is_short());
    assert(!pos.is_flat());

    pos.quantity = -100.0;
    assert(pos.is_short());
    assert(!pos.is_long());

    pos.quantity = 0.0;
    assert(pos.is_flat());

    std::cout << "PASS: test_position_flags\n";
}

int main() {
    std::cout << "=== Portfolio Tests ===\n";
    test_portfolio_initial_cash();
    test_portfolio_buy_reduces_cash();
    test_portfolio_buy_creates_position();
    test_portfolio_sell_removes_position();
    test_portfolio_weighted_avg_cost();
    test_portfolio_equity();

    std::cout << "\n=== Position Tests ===\n";
    test_position_unrealized_pnl();
    test_position_flags();

    std::cout << "\nAll portfolio tests passed!\n";
    return 0;
}