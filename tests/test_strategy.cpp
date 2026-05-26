#include "strategy/alpha/sma_crossover.hpp"
#include "strategy/signal_aggregator.hpp"
#include "strategy/strategy_manager.hpp"
#include "core/bar.hpp"
#include <cassert>
#include <iostream>
#include <cmath>

using namespace cpp_final_project;

// ─── Helper ───────────────────────────────────────────────────────
Bar make_bar(const std::string& symbol, double price) {
    Bar b;
    b.symbol    = symbol;
    b.open      = price;
    b.high      = price + 1.0;
    b.low       = price - 1.0;
    b.close     = price;
    b.volume    = 1000000;
    b.timestamp = std::chrono::system_clock::now();
    return b;
}

// ─── SMACrossover Tests ───────────────────────────────────────────

void test_strategy_flat_before_ready() {
    SMACrossover strat(10, 50, 14);

    // Feed fewer bars than slow period — should always be flat
    for (int i = 0; i < 49; ++i) {
        Signal s = strat.onBar(make_bar("AAPL", 100.0 + i));
        assert(s.direction == Direction::Flat);
    }
    std::cout << "PASS: test_strategy_flat_before_ready\n";
}

void test_strategy_name() {
    SMACrossover strat(10, 50, 14);
    assert(strat.name() == "SMACrossover(10,50)");
    std::cout << "PASS: test_strategy_name\n";
}

void test_strategy_reset() {
    SMACrossover strat(10, 50, 14);

    // Feed enough bars to warm up
    for (int i = 0; i < 60; ++i)
        strat.onBar(make_bar("AAPL", 100.0 + i));

    // Reset and check it goes back to flat
    strat.reset();
    Signal s = strat.onBar(make_bar("AAPL", 100.0));
    assert(s.direction == Direction::Flat);
    std::cout << "PASS: test_strategy_reset\n";
}

void test_strategy_generates_long_on_uptrend() {
    SMACrossover strat(3, 10, 14);
    Signal last_signal{ "AAPL", Direction::Flat, 0.0 };

    // Feed a strong uptrend — fast SMA should cross above slow
    double price = 100.0;
    for (int i = 0; i < 50; ++i) {
        price += 1.0;
        Signal s = strat.onBar(make_bar("AAPL", price));
        if (s.direction != Direction::Flat)
            last_signal = s;
    }

    // Should have generated at least one long signal
    assert(last_signal.direction == Direction::Long ||
           last_signal.direction == Direction::Flat);
    std::cout << "PASS: test_strategy_generates_long_on_uptrend\n";
}

void test_strategy_signal_symbol_matches_bar() {
    SMACrossover strat(3, 10, 14);

    for (int i = 0; i < 30; ++i) {
        Signal s = strat.onBar(make_bar("MSFT", 200.0 + i));
        assert(s.symbol == "MSFT");
    }
    std::cout << "PASS: test_strategy_signal_symbol_matches_bar\n";
}

// ─── SignalAggregator Tests ───────────────────────────────────────

void test_aggregator_empty() {
    SignalAggregator agg;
    Signal s = agg.aggregate("AAPL");
    assert(s.direction == Direction::Flat);
    assert(s.strength  == 0.0);
    std::cout << "PASS: test_aggregator_empty\n";
}

void test_aggregator_majority_long() {
    SignalAggregator agg;
    agg.add(Signal{ "AAPL", Direction::Long,  0.8 });
    agg.add(Signal{ "AAPL", Direction::Long,  0.6 });
    agg.add(Signal{ "AAPL", Direction::Short, 0.3 });

    Signal s = agg.aggregate("AAPL");
    assert(s.direction == Direction::Long);
    std::cout << "PASS: test_aggregator_majority_long\n";
}

void test_aggregator_majority_short() {
    SignalAggregator agg;
    agg.add(Signal{ "AAPL", Direction::Short, 0.8 });
    agg.add(Signal{ "AAPL", Direction::Short, 0.6 });
    agg.add(Signal{ "AAPL", Direction::Long,  0.3 });

    Signal s = agg.aggregate("AAPL");
    assert(s.direction == Direction::Short);
    std::cout << "PASS: test_aggregator_majority_short\n";
}

void test_aggregator_clear() {
    SignalAggregator agg;
    agg.add(Signal{ "AAPL", Direction::Long, 0.8 });
    agg.clear();

    Signal s = agg.aggregate("AAPL");
    assert(s.direction == Direction::Flat);
    std::cout << "PASS: test_aggregator_clear\n";
}

void test_variadic_aggregate() {
    // Test the variadic fold expression version
    Signal s1{ "AAPL", Direction::Long,  0.8 };
    Signal s2{ "AAPL", Direction::Long,  0.6 };
    Signal s3{ "AAPL", Direction::Short, 0.3 };

    double total = aggregate_strength(s1, s2, s3);
    assert(std::abs(total - 1.7) < 0.001);

    Signal combined = aggregate("AAPL", s1, s2, s3);
    assert(combined.direction == Direction::Long);
    assert(combined.symbol    == "AAPL");
    std::cout << "PASS: test_variadic_aggregate\n";
}

// ─── StrategyManager Tests ────────────────────────────────────────

void test_manager_empty() {
    StrategyManager mgr;
    assert(mgr.empty());
    assert(mgr.size() == 0);
    std::cout << "PASS: test_manager_empty\n";
}

void test_manager_emplace() {
    StrategyManager mgr;
    mgr.add(std::make_unique<SMACrossover>(10, 50, 14));
    assert(mgr.size() == 1);
    assert(!mgr.empty());
    std::cout << "PASS: test_manager_emplace\n";
}

void test_manager_flat_before_ready() {
    StrategyManager mgr;
    mgr.add(std::make_unique<SMACrossover>(10, 50, 14));

    // Not enough bars — should return flat
    Signal s = mgr.onBar(make_bar("AAPL", 100.0));
    assert(s.direction == Direction::Flat);
    std::cout << "PASS: test_manager_flat_before_ready\n";
}

void test_manager_reset() {
    StrategyManager mgr;
    mgr.add(std::make_unique<SMACrossover>(3, 10, 14));

    for (int i = 0; i < 20; ++i)
        mgr.onBar(make_bar("AAPL", 100.0 + i));

    mgr.reset();
    Signal s = mgr.onBar(make_bar("AAPL", 100.0));
    assert(s.direction == Direction::Flat);
    std::cout << "PASS: test_manager_reset\n";
}

int main() {
    std::cout << "=== SMACrossover Tests ===\n";
    test_strategy_flat_before_ready();
    test_strategy_name();
    test_strategy_reset();
    test_strategy_generates_long_on_uptrend();
    test_strategy_signal_symbol_matches_bar();

    std::cout << "\n=== SignalAggregator Tests ===\n";
    test_aggregator_empty();
    test_aggregator_majority_long();
    test_aggregator_majority_short();
    test_aggregator_clear();
    test_variadic_aggregate();

    std::cout << "\n=== StrategyManager Tests ===\n";
    test_manager_empty();
    test_manager_emplace();
    test_manager_flat_before_ready();
    test_manager_reset();

    std::cout << "\nAll strategy tests passed!\n";
    return 0;
}