#pragma once

#include "strategy/strategy_base.hpp"
#include "strategy/indicators/sma.hpp"
#include "strategy/indicators/rsi.hpp"
#include <string>
#include <ostream>

namespace cpp_final_project {

// ─── SMA Crossover Strategy ───────────────────────────────────────
// Classic trend-following strategy:
//   Fast SMA crosses ABOVE slow SMA → LONG signal
//   Fast SMA crosses BELOW slow SMA → SHORT signal
//   RSI filter prevents trading into overbought/oversold extremes
//
// Inherits from StrategyBase — satisfies IsStrategy concept
// Uses SMA and RSI indicators

class SMACrossover : public StrategyBase {
public:

    // Constructor — configurable periods
    SMACrossover(size_t fast_period = 10,
                 size_t slow_period = 50,
                 size_t rsi_period  = 14)
        : fast_sma_(fast_period)
        , slow_sma_(slow_period)
        , rsi_(rsi_period)
        , prev_fast_(0.0)
        , prev_slow_(0.0)
        , bar_count_(0)
    {}

    // ── StrategyBase interface ────────────────────────────────────

    // Called on every bar — core strategy logic lives here
    Signal onBar(const Bar& bar) override {
        double price = bar.close;
        ++bar_count_;

        // Update all indicators
        fast_sma_.update(price);
        slow_sma_.update(price);
        rsi_.update(price);

        // Not ready yet — return flat signal
        if (!fast_sma_.ready() || !slow_sma_.ready()) {
            return Signal{ bar.symbol, Direction::Flat, 0.0 };
        }

        double fast = fast_sma_.value();
        double slow = slow_sma_.value();

        // Detect crossover — compare current vs previous
        bool crossed_above = (prev_fast_ <= prev_slow_) &&
                             (fast       >  slow);
        bool crossed_below = (prev_fast_ >= prev_slow_) &&
                             (fast       <  slow);

        // Store current values for next bar
        prev_fast_ = fast;
        prev_slow_ = slow;

        // ── RSI filter ────────────────────────────────────────────
        // Don't go long if already overbought
        // Don't go short if already oversold
        if (rsi_.ready()) {
            if (crossed_above && rsi_.is_overbought())
                return Signal{ bar.symbol, Direction::Flat, 0.0 };
            if (crossed_below && rsi_.is_oversold())
                return Signal{ bar.symbol, Direction::Flat, 0.0 };
        }

        // ── Signal strength ───────────────────────────────────────
        // How far apart are the SMAs? Wider gap = stronger signal
        double gap      = std::abs(fast - slow);
        double strength = std::min(gap / slow, 1.0);

        // ── Generate signal ───────────────────────────────────────
        if (crossed_above)
            return Signal{ bar.symbol, Direction::Long,  strength };
        if (crossed_below)
            return Signal{ bar.symbol, Direction::Short, strength };

        // No crossover this bar
        return Signal{ bar.symbol, Direction::Flat, 0.0 };
    }

    std::string name() const override {
        return "SMACrossover(" +
               std::to_string(fast_sma_.period()) + "," +
               std::to_string(slow_sma_.period()) + ")";
    }

    void reset() override {
        fast_sma_.reset();
        slow_sma_.reset();
        rsi_.reset();
        prev_fast_ = 0.0;
        prev_slow_ = 0.0;
        bar_count_ = 0;
    }

    // ── Accessors for monitoring ──────────────────────────────────
    double fast_value() const { return fast_sma_.ready() ? fast_sma_.value() : 0.0; }
    double slow_value() const { return slow_sma_.ready() ? slow_sma_.value() : 0.0; }
    double rsi_value()  const { return rsi_.ready()      ? rsi_.value()      : 0.0; }

    // Custom stream output
    friend std::ostream& operator<<(std::ostream& os,
                                    const SMACrossover& s) {
        os << "[" << s.name() << "] "
           << "fast=" << s.fast_value()
           << " slow=" << s.slow_value()
           << " rsi="  << s.rsi_value();
        return os;
    }

private:
    SMA<double> fast_sma_;
    SMA<double> slow_sma_;
    RSI<double> rsi_;
    double      prev_fast_;
    double      prev_slow_;
    size_t      bar_count_;
};

} // namespace cpp_final_project