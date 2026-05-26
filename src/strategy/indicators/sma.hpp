#pragma once

#include "core/types.hpp"
#include "core/concepts.hpp"
#include <deque>
#include <numeric>
#include <ostream>
#include <stdexcept>

namespace cpp_final_project {

// ─── Simple Moving Average ────────────────────────────────────────
// Maintains a rolling window of prices and computes their average
// Satisfies IsIndicator concept from concepts.hpp:
//   update(Price) — feed a new price
//   value()       — get current SMA value
//   ready()       — true once window is full

template<typename T = Price>
requires Numeric <T>
class SMA {
public:
    // Constructor takes the window period
    explicit SMA(size_t period)
        : period_(period)
        , sum_(0.0)
    {
        if (period == 0 )
            throw std::invalid_argument("SMA period must be > 0");

    }

    // Feed a new price into the indicator
    void update( T price) {
        window_.push_back(price);
        sum_ += price;

        // Drop oldest value if window is full
        if (window_.size() > period_) {
            sum_ -= window_.front();
            window_.pop_front();
        }
    }

    // Current SMA value
    T value() const {
        if (!ready())
            throw std::runtime_error("SMA not ready yet");
        return static_cast<T>(sum_ / period_);
    }

    // True once we have enough bars to fill the window
    bool ready() const{
        return window_.size() == period_;
    }

    // How many bars we have so far
    size_t count() const { return window_.size(); }
    size_t period() const { return period_; }

    // Reset all state
    void reset() {
        window_.clear();
        sum_ = 0.0;
    }

    // Custom stream output
    friend std::ostream& operator<<(std::ostream& os, const SMA& s) {
        os << "SMA(" << s.period_ << ")";
        if (s.ready())
            os << " = " << s.value();
        else
            os << " [warming up: " << s.count()
               << "/" << s.period_ << "]";
        return os;
    }


private:
    size_t period_;
    double sum_;
    std::deque<T> window_;
};

// ─── Convenience type aliases ─────────────────────────────────────
using SMAd = SMA<double>;
using SMAf = SMA<float>;

} // namespace cpp_final_project