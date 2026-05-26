#pragma once

#include "strategy/strategy_base.hpp"
#include "strategy/signal.hpp"
#include "strategy/signal_aggregator.hpp"
#include "events/event_queue.hpp"
#include <vector>
#include <memory>
#include <ostream>

namespace cpp_final_project {

struct StrategyManager {

    void add(std::unique_ptr<StrategyBase> strategy) {
        std::cout << "Registered: " << *strategy << "\n";
        strategies_.push_back(std::move(strategy));
    }

    Signal onBar(const Bar& bar) {
        if (strategies_.empty())
            return Signal{ bar.symbol, Direction::Flat, 0.0 };

        SignalAggregator aggregator;
        for (auto& strategy : strategies_) {
            Signal s = strategy->onBar(bar);
            if (s.direction != Direction::Flat)
                aggregator.add(s);
        }
        return aggregator.aggregate(bar.symbol);
    }

    // Templated on the queue type so any queue exposing push(Event)
    // can plug in here (e.g. PriorityEventQueue).
    template<typename Queue>
    void onBar(const Bar& bar, Queue& queue) {
        Signal combined = onBar(bar);
        if (combined.direction != Direction::Flat)
            queue.push(SignalEvent{ combined });
    }

    void reset() {
        for (auto& s : strategies_)
            s->reset();
    }

    size_t size()  const { return strategies_.size(); }
    bool   empty() const { return strategies_.empty(); }

    friend std::ostream& operator<<(std::ostream& os,
                                    const StrategyManager& sm) {
        os << "[StrategyManager] "
           << sm.strategies_.size()
           << " strategies registered\n";
        for (const auto& s : sm.strategies_)
            os << "  - " << s->name() << "\n";
        return os;
    }

private:
    std::vector<std::unique_ptr<StrategyBase>> strategies_;
};

} // namespace cpp_final_project
