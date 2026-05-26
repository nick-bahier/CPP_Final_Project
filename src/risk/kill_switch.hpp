#pragma once

#include "core/types.hpp"
#include <atomic>
#include <string>
#include <ostream>
#include <iostream>

namespace cpp_final_project {

// ─── KillSwitch ───────────────────────────────────────────────────
// Emergency halt mechanism using std::atomic<bool>
// std::atomic ensures thread-safe reads/writes across threads
// If market data and strategy run on separate threads,
// the kill switch safely halts both without a mutex

struct KillSwitch {

    explicit KillSwitch(double max_drawdown  = 0.10,
                        double max_daily_loss = 0.05)
        : max_drawdown_(max_drawdown)
        , max_daily_loss_(max_daily_loss)
        , halted_(false)
        , halt_reason_("")
    {}

    // Check current drawdown — returns true if halted
    bool check(double current_drawdown, double current_return) {
        if (halted_.load()) return true;

        if (current_drawdown < -max_drawdown_) {
            halt("Max drawdown breached: " +
                 std::to_string(current_drawdown * 100.0) + "%");
            return true;
        }
        if (current_return < -max_daily_loss_) {
            halt("Daily loss limit breached: " +
                 std::to_string(current_return * 100.0) + "%");
            return true;
        }
        return false;
    }

    void halt(const std::string& reason = "Manual halt") {
        halted_.store(true);  // atomic write — thread safe
        halt_reason_ = reason;
        std::cout << "\n[KillSwitch] HALTED: " << reason << "\n\n";
    }

    void reset() {
        halted_.store(false);
        halt_reason_ = "";
    }

    bool        is_halted()   const { return halted_.load(); }
    std::string halt_reason() const { return halt_reason_; }

    explicit operator bool() const { return halted_.load(); }

    friend std::ostream& operator<<(std::ostream& os,
                                    const KillSwitch& ks) {
        os << "[KillSwitch] "
           << (ks.halted_.load() ? "HALTED" : "ACTIVE")
           << " | max_dd=" << ks.max_drawdown_ * 100.0 << "%";
        if (ks.halted_.load())
            os << " | reason: " << ks.halt_reason_;
        return os;
    }

private:
    double            max_drawdown_;
    double            max_daily_loss_;
    std::atomic<bool> halted_;       // atomic — thread safe
    std::string       halt_reason_;
};

} // namespace cpp_final_project
