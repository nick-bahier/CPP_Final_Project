# cpp_final_project — Algorithmic Trading Backtester

A backtesting engine that simulates how a trading strategy would have
performed on real historical stock data. Written in C++23.
 
---

## What It Does

A backtester answers the question: **"If I had followed this strategy over
the past 4 years, how much money would I have made or lost?"**

It works by loading historical price data, simulating trades day by day
as if you were trading in real time, and producing a performance report
at the end. This is how quantitative funds evaluate strategies before
putting real money to work.

### The Full Pipeline

```
CSV Data → DataFeed → EventQueue → Strategy → Risk → Broker → Portfolio → Report
```

1. **Loads** real OHLCV price data for AAPL, MSFT, and GOOGL (2020–2024)
2. **Streams** bars one at a time through an event-driven engine
3. **Runs** an SMA Crossover strategy with RSI filter
4. **Sizes** positions using the Kelly Criterion
5. **Gates** every order through a pre-trade risk manager
6. **Simulates** realistic fills with slippage and commission
7. **Tracks** portfolio equity and drawdown in real time
8. **Reports** return, drawdown, win rate, and trade count
### Terminal Transcript

```
=================================
      cpp_final_project v0.1
=================================
 
Loading data...
[DataFeed] total: 1006 bars | consumed: 0 | remaining: 1006
Loaded in ~30ms
 
=== Sync vs Async Benchmark ===
Sync  load (3 files): ~45ms
Async load (3 files): ~15ms
Speedup: ~2–3x
 
Registered: [Strategy: SMACrossover(10,50)]
[StrategyManager] 1 strategies registered
  - SMACrossover(10,50)
 
Running backtest...
=================================
 
[Order #1] AAPL | SELL 27 @ 67.06  | commission: 0.135
[Order #2] AAPL | BUY   1 @ 66.68  | commission: 0.005
[Order #3] AAPL | SELL  1 @ 104.91 | commission: 0.005
[Order #4] AAPL | BUY   1 @ 130.87 | commission: 0.005
[Order #5] AAPL | BUY   1 @ 147.28 | commission: 0.005
[Order #6] AAPL | BUY   1 @ 184.40 | commission: 0.005
 
========== Performance Report ==========
Total Return  : -3.18%
Max Drawdown  : -3.65%
Total Trades  : 6
Total Signals : 25
=========================================
[BacktestBroker] fills: 6  commission: 0.16
[Portfolio]      cash=$101,386  positions: 1
[RiskManager]    approved=6  rejected=0
[KillSwitch]     ACTIVE | max_dd=15%
 
=== Timing Summary ===
Data load    : ~30ms
Backtest run : <5ms
 
=== Iterator + STL Demo ===
Highest close : 195.893
Lowest close  : 54.163
 
=== Signal Aggregator Demo ===
S1       : [Signal] AAPL | LONG  | strength: 0.8
S2       : [Signal] AAPL | LONG  | strength: 0.6
S3       : [Signal] AAPL | SHORT | strength: 0.3
Combined : [Signal] AAPL | LONG  | strength: 0.567
 
=== Indicator Demo ===
Bar 200:
  SMA(20) = 111.9
  EMA(20) = 113.598
  RSI(14) = 54.019 [NEUTRAL]
Bar 800:
  SMA(20) = 148.281
  EMA(20) = 147.126
  RSI(14) = 58.541 [NEUTRAL]
```

### Test Output

```
All bar tests passed!        (3 tests)
All indicator tests passed!  (13 tests)
All portfolio tests passed!  (8 tests)
All strategy tests passed!   (14 tests)
All CSV loader tests passed! (13 tests)
```
 
---

## C++ Techniques Used

### Advanced Templates

**Fold Expressions — `signal_aggregator.hpp`**

```cpp
template<typename... Signals>
double aggregate_strength(Signals const&... signals) {
    return (... + signals.strength);  // fold expression
}
```

Expands at compile time to `s1.strength + s2.strength + s3.strength` — no loop, no heap.

**TT\<T\> Tag Types — `strategy_base.hpp`**

```cpp
template<class T> struct TT {};
 
template<typename T>
struct StrategyHolder {
    virtual std::unique_ptr<StrategyBase> create(TT<T>&&) = 0;
};
```

**Variadic Inheritance — Abstract Factory**

```cpp
template<typename... Ts>
struct StrategyFactory : public StrategyHolder<Ts>... {
    template<typename T>
    std::unique_ptr<StrategyBase> create() {
        return this->StrategyHolder<T>::create(TT<T>{});
    }
};
```

**Typelists + Type Traits — `concepts.hpp`**

```cpp
template<typename... Ts> struct typelist {};
 
template<class T> struct Length;
template<class T, typename... Us>
struct Length<typelist<T, Us...>> {
    static size_t constexpr value = 1 + Length<typelist<Us...>>::value;
};
 
template<class T> struct is_numeric : std::false_type {};
template<> struct is_numeric<double> : std::true_type {};
```

**Custom `operator<<` — Every file**

Every struct has a custom stream operator for clean terminal output.
 
---

### Iterators

**Custom STL Iterator — `bar_iterator.hpp`**

```cpp
struct BarIterator {
    using iterator_category = std::random_access_iterator_tag;
    using value_type        = Bar;
    using difference_type   = std::ptrdiff_t;
    using pointer           = const Bar*;
    using reference         = const Bar&;
};
 
// Works with all STL algorithms automatically:
auto max_it = std::max_element(feed.begin(), feed.end(), ...);
for (const auto& bar : feed) { ... }
```

**`std::accumulate` with Lambda — `signal_aggregator.hpp`**

```cpp
double total = std::accumulate(
    signals_.begin(), signals_.end(), 0.0,
    [](double sum, const Signal& s) {
        return sum + s.strength;
    });
```
 
---

### Concepts, SFINAE, Standard Library

**C++20 Concepts — All indicators**

```cpp
template<typename T = Price>
requires Numeric<T>
class SMA { ... };
 
template<typename T>
concept IsIndicator = requires(T t, Price p) {
    { t.update(p) } -> std::same_as<void>;
    { t.value()   } -> std::convertible_to<Price>;
    { t.ready()   } -> std::convertible_to<bool>;
};
```

**SFINAE + `enable_if` — `concepts.hpp`**

Old and new style shown side by side to demonstrate the evolution:

```cpp
// C++11 way — SFINAE
template<class T, class = std::enable_if_t<std::is_arithmetic_v<T>>>
struct is_numeric_sfinae : std::true_type {};
 
// C++20 way — Concepts
template<typename T>
concept Numeric = std::integral<T> || std::floating_point<T>;
```

**`std::optional`, `std::filesystem`, `std::invocable`** — used throughout.
 
---

### Visitors and Design Patterns

**`std::variant` + Visitor — `event.hpp`**

```cpp
using Event = std::variant<MarketEvent, SignalEvent, OrderEvent,
                           FillEvent, HaltEvent>;
 
std::visit([&](auto&& e) {
    using T = std::decay_t<decltype(e)>;
    if constexpr (std::is_same_v<T, SignalEvent>) {
        // handle signal
    }
}, *event);
```
 
---

### CRTP — Static Polymorphism

**CRTP — `strategy_base.hpp`**

```cpp
template<typename Derived>
struct CRTPStrategy {
    Signal onBar(const Bar& b) const {
        return static_cast<Derived const&>(*this).onBarImpl(b);
    }
};
```

Zero vtable overhead — all dispatch resolved at compile time.
 
---

### Concurrency

**`std::future` + `std::async` — `csv_loader.cpp`**

```cpp
for (size_t i = 0; i < paths.size(); ++i)
    futures.push_back(
        std::async(std::launch::async, CSVLoader::load, paths[i], symbols[i])
    );
for (auto& f : futures)
    results.push_back(f.get());
```

Result: ~2–3x speedup. All three files load in parallel.

**`std::atomic` — `kill_switch.hpp`**

```cpp
std::atomic<bool> halted_;
halted_.store(true);   // thread-safe write
halted_.load();        // thread-safe read
```
 
---

## Architecture

### Event-Driven Design

Every component communicates through a single `EventQueue`. No component
calls another directly.

```
MarketEvent → StrategyManager → SignalEvent → RiskManager → Broker → Portfolio
```

This means any component can be tested in isolation. Swapping the broker
requires zero changes to the strategy or portfolio.

**Alternative rejected:** Direct function calls between components. Creates
tight coupling — changing the broker interface would break strategy,
portfolio, and risk manager simultaneously.

### Strategy as Virtual Base + CRTP

Two strategy interfaces exist side by side:
- `StrategyBase` — virtual dispatch, runtime polymorphism, used by `StrategyManager`
- `CRTPStrategy<Derived>` — static polymorphism, zero vtable overhead, shown for contrast
  `StrategyManager` uses the virtual base because strategy types are
  determined at runtime.

### Custom Iterator Over Range Adaptor

`BarIterator` was implemented as a full random access iterator rather than
a range adaptor because it directly demonstrates `iterator_traits` and
gives `DataFeed` a clean `begin()`/`end()` interface compatible with
every STL algorithm.
 
---

## How It Was Built

Built over 4 weeks in strict dependency order — each file only depending
on files already written and tested.

**Week 1:** Core types, Bar, concepts, events, iterator, CSV loader, DataFeed, basic main

**Week 2:** SMA, EMA, RSI indicators, SMA Crossover strategy, StrategyManager

**Week 3:** Order, BacktestBroker, Portfolio, Performance tracking

**Week 4:** RiskManager, PositionSizer, KillSwitch, Timer, tests

 
---

## Alternative Approaches and Why Rejected

### 1. Inheritance-Based Events vs `std::variant`

**Rejected:**
```cpp
struct Event { virtual void process(Engine&) = 0; };
```

Requires heap allocation per event, needs `dynamic_cast` to inspect type,
adding a new event type requires modifying the base class. `std::variant`
gives compiler-enforced exhaustiveness via `std::visit`.

### 2. Fixed Position Sizing vs Kelly Criterion

**Rejected:** Fixed 100 shares per trade.

Ignores signal confidence — a strong and weak signal trade the same size.
Kelly sizes each trade optimally given historical edge:

```cpp
double kelly_f = (win_rate_ * win_loss_ratio_ - q) / win_loss_ratio_;
kelly_f *= sig.strength;
```

### 3. Synchronous Data Loading vs `std::async`

**Rejected:** Sequential loop over symbols.

All three symbols are independent. `std::async` loads them in parallel.
Measured result: ~45ms sequential → ~15ms concurrent. ~2–3x speedup.

### 4. `std::map` vs `std::unordered_map` for Positions

**Considered:** `unordered_map` with custom `SymbolHash` for O(1) lookup.

For 3-5 symbols the performance difference is unmeasurable. `std::map`
gives sorted iteration for free and requires no custom hash. Added
complexity not justified at this scale.

### 5. CRTP as Primary Interface vs Virtual Dispatch

**Considered:** CRTP for all strategies — zero vtable overhead.

Cannot store mixed strategy types in a single `std::vector`. `StrategyManager`
needs runtime polymorphism. CRTP is included alongside `StrategyBase` to
demonstrate static polymorphism and contrast with virtual dispatch.

### 6. Parallel `std::reduce` vs `std::accumulate`

**Considered:** `std::reduce` with `std::execution::par_unseq` for Sharpe
ratio computation.

The returns vector has ~1000 elements. Thread overhead would exceed any gain.
Parallel algorithms make sense at millions of data points. `std::accumulate`
is clearer and correct at this scale.
 
---

## Building

```bash
git clone <repo>
cd cpp_final_project
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j4
```

### Download Data

```bash
python3 -m venv venv
source venv/bin/activate
pip install yfinance pandas
python3 scripts/download_data.py
```

### Run

```bash
cd build
./cpp_final_project
```

### Run Tests

```bash
./tests/test_bar && ./tests/test_indicators && ./tests/test_portfolio && ./tests/test_strategy && ./tests/test_csv_loader
```
 
---

## Project Structure

```
cpp_final_project/
├── src/
│   ├── core/           # Types, Bar, Concepts, Timer
│   ├── data/           # CSVLoader, DataFeed, BarIterator
│   ├── events/         # Event, EventQueue
│   ├── strategy/       # StrategyBase, SMA/EMA/RSI, SMA Crossover
│   ├── execution/      # Order, BacktestBroker
│   ├── portfolio/      # Portfolio
│   ├── risk/           # RiskManager, PositionSizer, KillSwitch
│   └── main.cpp
├── tests/              # Unit tests — no external framework
├── data/historical/    # AAPL, MSFT, GOOGL CSV data
└── CMakeLists.txt
```