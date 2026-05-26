#pragma once

#include "bar.hpp"
#include <type_traits>
#include <concepts>

namespace cpp_final_project {

// Forward declaration — Signal is defined elsewhere but the concepts below
// need to refer to it, so we declare it here without pulling in the header.
struct Signal;

// ─── Tag type (TT<T> pattern) ────────────────────────────────────
// Empty struct used only to carry a type at the function-call level.
// Lets us dispatch on T without ever actually creating a T value.
template<class T>
struct TT {};

// ─── Typelist ────────────────────────────────────────────────────
// A type-level "list" — used for compile-time iteration over types.
template<typename... Ts>
struct typelist {};

// ─── Length metafunction ─────────────────────────────────────────
// Recursively counts how many types are in a typelist at compile time.
// Base case: empty list → 0. Recursive case: 1 + length of the tail.
template<class TList> struct Length;

template<>
struct Length<typelist<>> {
    static size_t constexpr value = 0;
};

template<class T, typename... Us>
struct Length<typelist<T, Us...>> {
    static size_t constexpr value = 1 + Length<typelist<Us...>>::value;
};

// ─── is_numeric type trait ───────────────────────────────────────
// Classic SFINAE-style trait: default to false, specialize to true
// for the types we want to count as "numeric".
template<class T>
struct is_numeric : std::false_type {};

template<> struct is_numeric<int>    : std::true_type {};
template<> struct is_numeric<float>  : std::true_type {};
template<> struct is_numeric<double> : std::true_type {};

// _v helper so we can write is_numeric_v<T> instead of is_numeric<T>::value
template<class T>
inline constexpr bool is_numeric_v = is_numeric<T>::value;

// ─── Concepts ────────────────────────────────────────────────────
// C++20 concepts — cleaner replacement for SFINAE. They let us
// constrain templates so the compiler errors point at the right place.
template<typename T>
concept Numeric = std::integral<T> || std::floating_point<T>;

// A Strategy is anything with an onBar(Bar) that returns a Signal.
// We don't care if it inherits from StrategyBase or uses CRTP — duck typing.
template<typename T>
concept IsStrategy = requires(T s, const Bar& b) {
    { s.onBar(b) } -> std::convertible_to<Signal>;
};

// An Indicator needs update / value / ready — that's the whole interface
// SMA, EMA, RSI all need to satisfy this.
template<typename T>
concept IsIndicator = requires(T t, Price p) {
    { t.update(p) } -> std::same_as<void>;
    { t.value()   } -> std::convertible_to<Price>;
    { t.ready()   } -> std::convertible_to<bool>;
};

// A DataFeed is any source that can produce bars one at a time.
template<typename T>
concept IsDataFeed = requires(T feed) {
    { feed.next()     } -> std::convertible_to<Bar>;
    { feed.has_next() } -> std::convertible_to<bool>;
    { feed.reset()    } -> std::same_as<void>;
};

} // namespace cpp_final_project
