#pragma once

#include "core/bar.hpp"
#include "strategy/signal.hpp"
#include <variant>
#include <iostream>

namespace cpp_final_project {

    // ── Event types ──────────────────────────────────────────────
    // Five kinds of events the backtester moves around. Keeping them
    // as separate structs (not an enum + union) means each one only
    // carries the fields it actually needs.
    struct MarketEvent { Bar bar; };                                                                  // new bar arrived
    struct SignalEvent  { Signal signal; };                                                           // strategy fired
    struct OrderEvent   { Symbol symbol; double quantity; double price; };                            // order sent to broker
    struct FillEvent    { Symbol symbol; double fill_price; double quantity; double commission; };    // broker filled it
    struct HaltEvent    {};                                                                           // stop the run

    // Event = a type-safe tagged union of the above. std::variant beats
    // a virtual base class here because there's a fixed, closed set of
    // event types — no need for runtime extensibility, and we avoid heap
    // allocation per event.
    using Event = std::variant<MarketEvent, SignalEvent, OrderEvent, FillEvent, HaltEvent>;

    // Visitor functor — one operator() per alternative in the variant.
    // std::visit picks the right overload at runtime based on which
    // alternative the variant currently holds.
    struct EventPrinter {
        void operator()(const MarketEvent& e) const { std::cout << "[MarketEvent] " << e.bar << "\n"; }
        void operator()(const SignalEvent& e)  const { std::cout << "[SignalEvent] " << e.signal << "\n"; }
        void operator()(const OrderEvent& e)   const { std::cout << "[OrderEvent] " << e.symbol << "\n"; }
        void operator()(const FillEvent& e)    const { std::cout << "[FillEvent] " << e.symbol << " @ " << e.fill_price << "\n"; }
        void operator()(const HaltEvent&)      const { std::cout << "[HaltEvent]\n"; }
    };

    inline void print_event(const Event& e) { std::visit(EventPrinter{}, e); }

} // namespace cpp_final_project