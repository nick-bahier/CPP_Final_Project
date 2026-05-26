#pragma once
#include "core/bar.hpp"
#include "core/concepts.hpp"
#include "strategy/signal.hpp"
#include <memory>
#include <string>
#include <iostream>

namespace cpp_final_project {

// ─── StrategyBase — runtime polymorphism via virtual dispatch ─────
// Standard OOP approach: an abstract base with virtual methods that
// concrete strategies override. Pays a vtable lookup per call but lets
// us store different strategies behind a single StrategyBase* / unique_ptr.
struct StrategyBase {
    virtual ~StrategyBase() = default;
    virtual Signal onBar(const Bar& bar) = 0;
    virtual std::string name() const = 0;
    virtual void reset() = 0;

    friend std::ostream& operator<<(std::ostream& os, const StrategyBase& s) {
        os << "[Strategy: " << s.name() << "]";
        return os;
    }
};

// ─── Holder pattern (TT<T> tag types) ───────────────────────────
// One holder per strategy type. The TT<T> parameter is just a tag —
// it carries the type T without us ever having to construct a T.
// This is what lets StrategyFactory below inherit from many holders
// at once and overload create() per type.
template<typename T>
struct StrategyHolder {
    virtual std::unique_ptr<StrategyBase> create(TT<T>&&) = 0;
    virtual ~StrategyHolder() = default;
};

// ─── StrategyFactory — variadic inheritance ─────────────────────
// Inherits from StrategyHolder<T> for every T in Ts... so it has
// one create() per strategy type. Call factory.create<MyStrategy>()
// and it dispatches to the right base's create(TT<MyStrategy>{}).
template<typename... Ts>
struct StrategyFactory : public StrategyHolder<Ts>... {
    // Pull every StrategyHolder<Ti>::create(TT<Ti>&&) into scope, then
    // route through virtual dispatch so the derived class's override
    // is the one that actually runs.
    using StrategyHolder<Ts>::create...;

    template<typename T>
    std::unique_ptr<StrategyBase> create() {
        return this->create(TT<T>{});
    }
};

// ─── CRTP — static polymorphism ─────────────────────────────────
// Curiously Recurring Template Pattern: the base takes the derived
// type as a template argument so it can downcast and call the
// derived's *Impl method directly. No vtable, no virtual call —
// everything resolves at compile time. Trade-off: you lose runtime
// polymorphism, so all callers need to know the concrete type.
// C++23 deducing this supersedes raw CRTP — shown here for contrast
template<typename Derived>
struct CRTPStrategy {
    Signal onBar(const Bar& bar) const {
        // static_cast to Derived is safe here because Derived inherits
        // from CRTPStrategy<Derived> — that's the CRTP contract.
        return static_cast<Derived const&>(*this).onBarImpl(bar);
    }
    std::string name() const {
        return static_cast<Derived const&>(*this).nameImpl();
    }
    void reset() {
        static_cast<Derived&>(*this).resetImpl();
    }
};

} // namespace cpp_final_project
