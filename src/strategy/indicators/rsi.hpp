#pragma once

#include "core/types.hpp"
#include "core/concepts.hpp"
#include <ostream>
#include <stdexcept>

namespace cpp_final_project {

// ─── Relative Strength Index ──────────────────────────────────────
// RSI measures momentum — how overbought or oversold a stock is
// Value between 0 and 100:
//   > 70 = overbought (consider selling)
//   < 30 = oversold   (consider buying)
//   = 50 = neutral
//
// Uses EMA internally for avg gain and avg loss smoothing
// Satisfies IsIndicator concept from concepts.hpp

template<typename T = Price>
requires Numeric<T>
class RSI {
public:

    explicit RSI(size_t period = 14) : period_(period) , avg_gain_(0.0) , avg_loss_(0.0) , prev_price_(0.0) , count_(0)
    {
        if (period == 0)
            throw std::invalid_argument("RSI period must be > 0");
    }

    // Feed a new price into the indicator
    void update(T price) {
        ++count_;

        if (count_ == 1) {
            // First price — just store it, no change to compute
            prev_price_ = price;
            return;
        }

        // Compute gain and loss from previous price
        double change = price - prev_price_;
        double gain   = change > 0 ? change : 0.0;
        double loss   = change < 0 ? -change : 0.0;

        if (count_ <= period_ + 1) {
            // Warmup — accumulate simple averages
            avg_gain_ += gain;
            avg_loss_ += loss;

            if (count_ == period_ + 1) {
                // End of warmup — convert to averages
                avg_gain_ /= period_;
                avg_loss_ /= period_;
            }
        } else {
            // Wilder's smoothing — same idea as EMA
            // avg = (prev_avg * (period-1) + current) / period
            avg_gain_ = (avg_gain_ * (period_ - 1) + gain) / period_;
            avg_loss_ = (avg_loss_ * (period_ - 1) + loss) / period_;
        }

        prev_price_ = price;
    }

    // Current RSI value — between 0 and 100
    T value() const {
        if (!ready())
            throw std::runtime_error("RSI not ready yet");

        // Avoid division by zero
        if (avg_loss_ == 0.0) return static_cast<T>(100.0);
        if (avg_gain_ == 0.0) return static_cast<T>(0.0);

        double rs  = avg_gain_ / avg_loss_;
        double rsi = 100.0 - (100.0 / (1.0 + rs));
        return static_cast<T>(rsi);
    }

    // Ready once warmup period is complete
    bool ready() const { return count_ > period_; }

    // Convenience methods for strategy use
    bool is_overbought() const { return ready() && value() > 70.0; }
    bool is_oversold()   const { return ready() && value() < 30.0; }
    bool is_neutral()    const { return ready() && value() >= 30.0 && value() <= 70.0; }

    size_t period() const { return period_; }
    size_t count()  const { return count_; }

    void reset() {
        avg_gain_   = 0.0;
        avg_loss_   = 0.0;
        prev_price_ = 0.0;
        count_      = 0;
    }

    // Custom stream output
    friend std::ostream& operator<<(std::ostream& os, const RSI& r) {
        os << "RSI(" << r.period_ << ")";
        if (r.ready()) {
            os << " = " << r.value();
            if      (r.is_overbought()) os << " [OVERBOUGHT]";
            else if (r.is_oversold())   os << " [OVERSOLD]";
            else                        os << " [NEUTRAL]";
        } else {
            os << " [warming up: " << r.count_
               << "/" << r.period_ << "]";
        }
            return os;
    }

private:
    size_t period_;
    double avg_gain_;
    double avg_loss_;
    double prev_price_;
    size_t count_;
};

// Convenience aliases
using RSId = RSI<double>;
using RSIf = RSI<float>;

} // namespace cpp_final_project