#pragma once

#include "signal.hpp"
#include "core/concepts.hpp"
#include <numeric>
#include <vector>

namespace cpp_final_project {

// ─── SignalAggregator ─────────────────────────────────────────────
// Combines multiple signals into one using fold expressions


// Variadic function that adds up all signal strengths.
// (... + signals.strength) is a unary left fold — the compiler
// expands it to: s1.strength + s2.strength + ... + sN.strength.
    template<typename... Signals>
    double aggregate_strength(Signals const&... signals) {
        return (... + signals.strength); // fold expression
    }

// Variadic function that combines multiple signals into one.
// Compile-time version: pass any number of signals and we vote on
// the majority direction, averaging strength across all of them.
    template<typename... Signals>
    Signal aggregate(Symbol symbol, Signals const&... signals) {
        // Fold expression to sum all strengths.
        double total = (... + signals.strength);
        // sizeof... gives the number of types/values in the pack.
        double count = sizeof...(signals);
        double avg   = total / count;

        // Pack expansion: signals.direction... unpacks to
        // s1.direction, s2.direction, ..., sN.direction inside the {}.
        std::vector<Direction> dirs = { signals.direction... };

        // Count votes for each direction
        int longs  = 0;
        int shorts = 0;
        for (auto d : dirs) {
            if (d == Direction::Long)  longs++;
            if (d == Direction::Short) shorts++;
        }

        // Majority wins
        Direction result = Direction::Flat;
        if (longs > shorts)  result = Direction::Long;
        if (shorts > longs)  result = Direction::Short;

        return Signal{ symbol, result, avg };
    }

// ─── Runtime aggregator ───────────────────────────────────────────
// For when strategies are registered at runtime not compile time
    struct SignalAggregator {
        void add(Signal s) { signals_.push_back(s); }

        Signal aggregate(Symbol symbol) const {
            if (signals_.empty())
                return Signal{ symbol, Direction::Flat, 0.0 };

            // std::accumulate folds the strengths into a running sum.
            double total = std::accumulate(
                    signals_.begin(), signals_.end(), 0.0,
                    [](double sum, const Signal& s) {
                        return sum + s.strength;
                    });

            double avg = total / signals_.size();

            int longs = 0, shorts = 0;
            for (const auto& s : signals_) {
                if (s.direction == Direction::Long)  longs++;
                if (s.direction == Direction::Short) shorts++;
            }

            Direction result = Direction::Flat;
            if (longs > shorts)  result = Direction::Long;
            if (shorts > longs)  result = Direction::Short;

            return Signal{ symbol, result, avg };
        }

        void clear() { signals_.clear(); }

    private:
        std::vector<Signal> signals_;
    };

} // namespace cpp_final_project