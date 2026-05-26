#pragma once

#include "core/bar.hpp"
#include <iterator>
#include <vector>

namespace cpp_final_project{

// ─── BarIterator ──────────────────────────────────────────────────
// A custom STL-style iterator over a vector of Bars
// Implements :
//   - operator*   gives the current Bar
//   - operator++  advances to next Bar
//   - operator==  and operator!= to compare
//   - All member type aliases iterator_traits expects

struct BarIterator {
    // ── Member type aliases  ──────────────────
    // These are what iterator_traits looks for
    // Tells STL algorithms everything they need to know
    using iterator_category = std::random_access_iterator_tag;
    using value_type = Bar;
    using difference_type = std::ptrdiff_t;
    using pointer = const Bar*;
    using reference = const Bar&;

    // ── Constructor ───────────────────────────────────────────────
    explicit BarIterator(const Bar* ptr) : ptr_(ptr) {}

    // operator* gives the element currently being iterated
    reference operator*() const { return *ptr_; }

    //operator-> for member access
    pointer operator->() const { return ptr_; }

    //prefix++ advances to next element
    BarIterator& operator++(){
        ++ptr_;
        return *this;
    }

    //postfix++ advances but retruns old position
    BarIterator operator++(int){
        BarIterator tmp = *this;
        ++ptr_;
        return tmp ;
    }

    //prefix -- goes back one element
    BarIterator& operator--(){
        --ptr_;
        return *this;
    }

    //postfix --
    BarIterator operator--(int){
        BarIterator tmp = *this;
        --ptr_;
        return tmp;
    }

    // Random access — jump forward or backward by n
    BarIterator operator+(difference_type n) const {
        return BarIterator(ptr_ + n);
    }

    BarIterator operator-(difference_type n) const {
        return BarIterator(ptr_ - n);
    }

    // Distance between two iterators
    difference_type operator-(const BarIterator& other) const {
        return ptr_ - other.ptr_;
    }

    // Subscript operator — random access like an array
    reference operator[](difference_type n) const {
        return *(ptr_ + n);
    }

    // ── Comparison operators ──────────────────────────────────────
    bool operator==(const BarIterator& other) const {
        return ptr_ == other.ptr_;
    }

    bool operator!=(const BarIterator& other) const {
        return ptr_ != other.ptr_;
    }

    bool operator<(const BarIterator& other) const {
        return ptr_ < other.ptr_;
    }

    bool operator>(const BarIterator& other) const {
        return ptr_ > other.ptr_;
    }

private:
    const Bar* ptr_;
};

// ─── BarSeries ────────────────────────────────────────────────────
// A container of Bars that produces BarIterators
// After this, you can write:
//   for (const auto& bar : series) { ... }
// or pass to any STL algorithm:
//   std::sort(series.begin(), series.end(), ...)

struct BarSeries {
    using value_type = Bar;
    explicit BarSeries(std::vector<Bar> bars) : bars_(std::move(bars)) {}

    // STL container interface
    BarIterator begin() const {
        return BarIterator(bars_.data());
    }

    BarIterator end() const {
        return BarIterator(bars_.data() + bars_.size());
    }

    size_t size()  const { return bars_.size(); }
    bool   empty() const { return bars_.empty(); }

    const Bar& operator[](size_t i) const { return bars_[i]; }
    const Bar& front() const { return bars_.front(); }
    const Bar& back()  const { return bars_.back(); }

    // Custom stream output
    friend std::ostream& operator<<(std::ostream& os, const BarSeries& s) {
        os << "[BarSeries] " << s.bars_.size() << " bars | "
           << "first: " << s.bars_.front().timestamp.time_since_epoch().count()
           << " last: " << s.bars_.back().timestamp.time_since_epoch().count();
        return os;
    }

private:
    std::vector<Bar> bars_;
};

} // namespace cpp_final_project