#include "core/bar.hpp"
#include "core/types.hpp"
#include "core/concepts.hpp"
#include "core/timer.hpp"
#include "data/csv_loader.hpp"
#include "data/data_feed.hpp"
#include "data/bar_iterator.hpp"
#include "events/event.hpp"
#include "events/event_queue.hpp"
#include "strategy/signal.hpp"
#include "strategy/signal_aggregator.hpp"
#include "strategy/strategy_base.hpp"
#include "strategy/strategy_manager.hpp"
#include "strategy/alpha/sma_crossover.hpp"
#include "strategy/indicators/sma.hpp"
#include "strategy/indicators/ema.hpp"
#include "strategy/indicators/rsi.hpp"
#include "execution/order.hpp"
#include "execution/backtest_broker.hpp"
#include "portfolio/portfolio.hpp"
#include "risk/risk_manager.hpp"
#include "risk/position_sizer.hpp"
#include "risk/kill_switch.hpp"
#include <iostream>
#include <filesystem>
#include <algorithm>
#include <fstream>

using namespace cpp_final_project;

// ─── Compile-time checks of the metaprogramming helpers ──────────
// These fail to compile if the metafunctions in concepts.hpp regress,
// so they double as tests that cost nothing at runtime.
static_assert(Length<typelist<int, double, float>>::value == 3);
static_assert(Length<typelist<>>::value == 0);
static_assert(is_numeric_v<double>);
static_assert(!is_numeric_v<std::string>);

// ─── Demo strategies for showcasing the template machinery ───────
// DemoFlatStrategy uses the classical virtual interface (StrategyBase).
// DemoCRTPStrategy uses CRTP for static dispatch — no vtable lookup.
// Both are minimal "always-flat" strategies that exist purely to
// prove the two interfaces compile and work.
struct DemoFlatStrategy : StrategyBase {
    Signal onBar(const Bar& bar) override {
        return Signal{ bar.symbol, Direction::Flat, 0.0 };
    }
    std::string name() const override { return "DemoFlat"; }
    void reset() override {}
};

struct DemoCRTPStrategy : CRTPStrategy<DemoCRTPStrategy> {
    Signal onBarImpl(const Bar& bar) const {
        return Signal{ bar.symbol, Direction::Long, 1.0 };
    }
    std::string nameImpl() const { return "DemoCRTP"; }
    void resetImpl() {}
};

// Concrete factory that knows how to build DemoFlatStrategy via the
// StrategyHolder<T>::create(TT<T>) hook.
struct DemoFactory : StrategyFactory<DemoFlatStrategy> {
    // Bring the templated create() back into scope — overriding the
    // virtual create(TT<T>&&) below would otherwise hide it.
    using StrategyFactory<DemoFlatStrategy>::create;

    std::unique_ptr<StrategyBase> create(TT<DemoFlatStrategy>&&) override {
        return std::make_unique<DemoFlatStrategy>();
    }
};

int main() {
    std::cout << "=================================\n";
    std::cout << "      cpp_final_project v0.1     \n";
    std::cout << "=================================\n\n";

    // ── Step 1: Load market data ──────────────────────────────────
    std::filesystem::path data_path = "../data/historical/AAPL.csv";
    if (!std::filesystem::exists(data_path)) {
        std::cerr << "No data file found at " << data_path << "\n";
        return 1;
    }

    Timer load_timer;
    std::cout << "Loading data...\n";
    DataFeed feed(data_path, "AAPL");
    std::cout << feed << "\n";
    std::cout << "Loaded in " << load_timer.elapsed_ms() << "ms\n\n";

    // ── Step 2: Async benchmark ───────────────────────────────────
    std::vector<std::filesystem::path> paths = {
            "../data/historical/AAPL.csv",
            "../data/historical/MSFT.csv",
            "../data/historical/GOOGL.csv"
    };
    std::vector<Symbol> symbols = { "AAPL", "MSFT", "GOOGL" };

    Timer sync_timer;
    for (size_t i = 0; i < paths.size(); ++i)
        CSVLoader::load(paths[i], symbols[i]);
    long long sync_ms = sync_timer.elapsed_ms();

    // MultiDataFeed wraps the async loader and produces one DataFeed
    // per symbol — exercises the concurrency path.
    Timer async_timer;
    MultiDataFeed multi(paths, symbols);
    long long async_ms = async_timer.elapsed_ms();

    std::cout << "=== Sync vs Async Benchmark ===\n";
    std::cout << multi << "\n";
    std::cout << "Sync  load (3 files): " << sync_ms  << "ms\n";
    std::cout << "Async load (3 files): " << async_ms << "ms\n";
    std::cout << "Speedup: "
              << (sync_ms > 0
                  ? std::to_string(sync_ms / std::max(async_ms, 1LL))
                  : "N/A")
              << "x\n\n";

    // ── Step 3: Set up components ─────────────────────────────────
    StrategyManager manager;
    manager.add(std::make_unique<SMACrossover>(10, 50, 14));
    std::cout << manager << "\n";

    // PriorityEventQueue orders events so a HaltEvent will always pop
    // before a MarketEvent in the same loop iteration.
    PriorityEventQueue queue;
    Portfolio   portfolio(100000.0);
    BacktestBroker broker;

    RiskManager risk;
    risk.max_notional    = 50000.0;
    risk.max_positions   = 5;
    risk.min_cash_buffer = 1000.0;

    KellySizer sizer(KellySize(0.55, 1.5, 0.25));
    KillSwitch kill_switch(0.15, 0.10);

    // ── Step 4: Main event loop ───────────────────────────────────
    std::cout << "Running backtest...\n";
    std::cout << "=================================\n\n";

    Timer backtest_timer;
    size_t bar_count    = 0;
    size_t signal_count = 0;

    // Simple equity tracking
    double peak_equity     = portfolio.initial_cash();
    double max_drawdown    = 0.0;
    std::vector<double> equity_curve;

    // Walk through history one bar at a time. For each bar:
    //   1. push a MarketEvent so anyone listening knows new data arrived
    //   2. let the strategy manager react and (maybe) push SignalEvents
    //   3. drain the queue, routing each event through the right handler
    for (const auto& bar : feed) {
        bar_count++;

        queue.push(MarketEvent{ bar });
        manager.onBar(bar, queue);

        while (!queue.empty()) {
            auto event = queue.pop();
            if (!event) break;

            // std::visit + generic lambda + if constexpr is the
            // idiomatic way to handle a std::variant. The lambda is
            // instantiated for each alternative, and dead branches
            // get compiled out.
            std::visit([&](auto&& e) {
                using T = std::decay_t<decltype(e)>;

                if constexpr (std::is_same_v<T, SignalEvent>) {
                    signal_count++;
                    const auto& sig = e.signal;

                    // Position sizing: convert the signal into a share count.
                    double qty = sizer.size_for(sig, portfolio, bar.close);
                    if (qty <= 0) return;

                    Order order = sig.direction == Direction::Long
                                  ? make_buy(sig.symbol, qty)
                                  : make_sell(sig.symbol, qty);

                    order.fill_price = bar.close;

                    // Risk gate — skip the order entirely if it's rejected.
                    Order checked = risk.check(order, portfolio);
                    if (checked.status == OrderStatus::Rejected)
                        return;

                    Order filled = broker.fill(order, bar);
                    portfolio.on_fill(filled);
                    std::cout << filled << "\n";
                }
            }, *event);
        }

        // Mark-to-market the portfolio at the latest close so we can
        // track equity and drawdown over time.
        std::map<Symbol, double> prices;
        prices[bar.symbol] = bar.close;
        double eq = portfolio.equity(prices);
        equity_curve.push_back(eq);
        if (eq > peak_equity) peak_equity = eq;
        // Drawdown = how far below the running peak we are, as a fraction.
        double dd = (eq - peak_equity) / peak_equity;
        if (dd < max_drawdown) max_drawdown = dd;

        // Hand drawdown + period return to the KillSwitch — it decides
        // whether to halt based on its configured thresholds.
        double period_return = (eq - portfolio.initial_cash())
                             / portfolio.initial_cash();
        if (kill_switch.check(max_drawdown, period_return)) {
            std::cout << "[KillSwitch] tripped at bar " << bar_count
                      << " — " << kill_switch.halt_reason() << "\n";
            break;
        }
    }

    long long backtest_ms = backtest_timer.elapsed_ms();

    // ── Step 5: Performance summary ───────────────────────────────
    double final_equity  = equity_curve.empty()
                           ? portfolio.initial_cash() : equity_curve.back();
    double total_return  = (final_equity - portfolio.initial_cash())
                           /  portfolio.initial_cash();

    std::cout << "\n========== Performance Report ==========\n";
    std::cout << "Total Return  : " << total_return * 100.0 << "%\n";
    std::cout << "Max Drawdown  : " << max_drawdown * 100.0 << "%\n";
    std::cout << "Total Trades  : " << broker.fill_count()  << "\n";
    std::cout << "Total Signals : " << signal_count          << "\n";
    std::cout << "=========================================\n";

    std::cout << broker    << "\n";
    std::cout << portfolio << "\n";
    std::cout << risk      << "\n";
    std::cout << kill_switch << "\n";

    std::cout << "\n=== Timing Summary ===\n";
    std::cout << "Data load    : " << load_timer.elapsed_ms() << "ms\n";
    std::cout << "Backtest run : " << backtest_ms             << "ms\n";

    // ── Step 6: STL iterator demo ─────────────────────────────────
    std::cout << "\n=== Iterator + STL Demo ===\n";
    auto max_it = std::max_element(feed.begin(), feed.end(),
                                   [](const Bar& a, const Bar& b) { return a.close < b.close; });
    auto min_it = std::min_element(feed.begin(), feed.end(),
                                   [](const Bar& a, const Bar& b) { return a.close < b.close; });
    std::cout << "Highest close : " << max_it->close << "\n";
    std::cout << "Lowest close  : " << min_it->close << "\n";

    // ── Step 7: Signal aggregator demo ────────────────────────────
    std::cout << "\n=== Signal Aggregator Demo ===\n";
    Signal s1{ "AAPL", Direction::Long,  0.8 };
    Signal s2{ "AAPL", Direction::Long,  0.6 };
    Signal s3{ "AAPL", Direction::Short, 0.3 };
    auto combined = aggregate("AAPL", s1, s2, s3);
    std::cout << "S1       : " << s1       << "\n";
    std::cout << "S2       : " << s2       << "\n";
    std::cout << "S3       : " << s3       << "\n";
    std::cout << "Combined : " << combined << "\n";

    // ── Step 8: Template showcase demo ────────────────────────────
    // Exercises CRTPStrategy + StrategyHolder/StrategyFactory + TT<T>.
    std::cout << "\n=== Template Showcase ===\n";
    DemoCRTPStrategy crtp_strat;
    Signal crtp_sig = crtp_strat.onBar(feed.front());
    std::cout << "CRTP (static dispatch): "
              << crtp_strat.name() << " → " << crtp_sig << "\n";

    DemoFactory factory;
    auto built = factory.create<DemoFlatStrategy>();
    std::cout << "Factory built: " << *built << "\n";

    // ── Step 9: Event-system demo ─────────────────────────────────
    // Push events in arbitrary order and watch HaltEvent come out first
    // because of the EventComparator priority.
    std::cout << "\n=== Event Priority Demo ===\n";
    PriorityEventQueue demo_queue;
    demo_queue.push(MarketEvent{ feed.front() });
    demo_queue.push(HaltEvent{});
    demo_queue.push(SignalEvent{ Signal{ "AAPL", Direction::Long, 0.7 } });
    while (auto ev = demo_queue.pop())
        print_event(*ev);

    // ── Step 10: Indicator demo ───────────────────────────────────
    // ScopedTimer prints the elapsed time when it goes out of scope.
    std::cout << "\n=== Indicator Demo ===\n";
    {
        ScopedTimer indicator_timer("Indicator demo");
        SMA<double> sma(20);
        EMA<double> ema(20);
        RSI<double> rsi(14);

        feed.reset();
        int count = 0;
        for (const auto& bar : feed) {
            sma.update(bar.close);
            ema.update(bar.close);
            rsi.update(bar.close);
            if (sma.ready() && rsi.ready() && count % 200 == 0) {
                std::cout << "Bar " << count << ":\n";
                std::cout << "  " << sma << "\n";
                std::cout << "  " << ema << "\n";
                std::cout << "  " << rsi << "\n";
            }
            count++;
        }
    }

    // ── Export equity curve ───────────────────────────────────────
    std::ofstream csv("../data/equity_curve.csv");
    csv << "bar,equity\n";
    for (size_t i = 0; i < equity_curve.size(); ++i)
        csv << i << "," << equity_curve[i] << "\n";
    csv.close();

    std::cout << "\n=================================\n";
    std::cout << "         Engine shutdown         \n";
    std::cout << "=================================\n";

    return 0;
}