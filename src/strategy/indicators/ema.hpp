#pragma once

#include "core/types.hpp"
#include "core/concepts.hpp"
#include <ostream>
#include <stdexcept>

namespace cpp_final_project {

// ─── Exponential Moving Average ───────────────────────────────────
// Unlike SMA which weights all prices equally,
// EMA gives more weight to recent prices via a multiplier
// Satisfies IsIndicator concept from concepts.hpp

template<typename T = Price>
requires Numeric<T>
class EMA {
public:

    explicit EMA(size_t period) : period_(period) , multiplier_(2.0 / (period + 1)) , value_(0.0) , count_(0)
        {
        if (period == 0)
            throw std::invalid_argument("EMA period must be > 0");
        }
    // Feed a new price into the indicator
    void update(T price) {
        ++count_;

        if (count_ == 1) {
            // Seed with first price
            value_ = price;
        } else if (count_ <= period_) {
            // Use simple average until window is full
            // Same trick as SMA for the warmup period
            value_ = value_ + (price - value_) / count_;
        } else {
            // EMA formula: new = price * k + old * (1 - k)
            // where k = 2 / (period + 1)
            value_ = (price * multiplier_) + (value_ * (1.0 - multiplier_));
        }
    }

    // Current EMA value
    T value() const {
        if (!ready())
            throw std::runtime_error("EMA not ready yet");
        return static_cast<T>(value_);
    }

    // Ready once we have seen at least period_ bars
    bool ready() const { return count_ >= period_; }

    size_t count()      const { return count_; }
    size_t period()     const { return period_; }
    double multiplier() const { return multiplier_; }

    void reset() { value_ = 0.0; count_ = 0;
    }

    // Custom stream output
    friend std::ostream& operator<<(std::ostream& os, const EMA& e) {
        os << "EMA(" << e.period_ << ")";
        if (e.ready())
            os << " = " << e.value();
        else
            os << " [warming up: " << e.count_
            << "/" << e.period_ << "]";
        return os;
    }

private:
    size_t period_;
    double multiplier_;  // k = 2 / (period + 1)
    double value_;
    size_t count_;
};

// Convenience aliases
using EMAd = EMA<double>;
using EMAf = EMA<float>;

} // namespace cpp_final_project
