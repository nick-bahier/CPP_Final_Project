#pragma once

#include "event.hpp"
#include <queue>
#include <optional>
#include <functional>

namespace cpp_final_project {

// Event priority — lower number = higher priority.
// Halt beats everything (we want to stop ASAP), then signals before
// orders before fills before market data. The if constexpr chain
// lets the compiler strip out the dead branches per visitor instance.
inline int event_priority(const Event& e) {
    return std::visit([](auto&& ev) -> int {
        using T = std::decay_t<decltype(ev)>;
        if constexpr (std::is_same_v<T, HaltEvent>)   return 0;
        if constexpr (std::is_same_v<T, SignalEvent>)  return 1;
        if constexpr (std::is_same_v<T, OrderEvent>)   return 2;
        if constexpr (std::is_same_v<T, FillEvent>)    return 3;
        if constexpr (std::is_same_v<T, MarketEvent>)  return 4;
        return 5;
    }, e);
}

// Priority comparator — std::priority_queue is a max-heap by default,
// so we flip the comparison: "a comes after b" means a has a HIGHER
// priority number, which means LOWER priority, which puts b on top.
struct EventComparator {
    bool operator()(const Event& a, const Event& b) const {
        return event_priority(a) > event_priority(b);
    }
};

// ─── PriorityEventQueue ──────────────────────────────────────────
// The heart of the backtester. Every component communicates by
// pushing and popping events. HaltEvent always processed first.
struct PriorityEventQueue {
    void push(Event e) { queue_.push(std::move(e)); }

    std::optional<Event> pop() {
        if (queue_.empty()) return std::nullopt;
        Event e = queue_.top();
        queue_.pop();
        return e;
    }

    bool   empty() const { return queue_.empty(); }
    size_t size()  const { return queue_.size();  }

    friend std::ostream& operator<<(std::ostream& os,
                                    const PriorityEventQueue& q) {
        os << "[PriorityEventQueue] size: " << q.queue_.size();
        return os;
    }

private:
    std::priority_queue<Event,
            std::vector<Event>,
            EventComparator> queue_;
};

} // namespace cpp_final_project