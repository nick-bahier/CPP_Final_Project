#pragma once

#include <chrono>
#include <string>
#include <iostream>
#include <ostream>

namespace cpp_final_project {

struct Timer {
    using clock = std::chrono::high_resolution_clock;

    Timer() : start_(clock::now()) {}

    long long elapsed_ns() const {
        return std::chrono::duration_cast<std::chrono::nanoseconds>(
            clock::now() - start_).count();
    }

    long long elapsed_us() const {
        return std::chrono::duration_cast<std::chrono::microseconds>(
            clock::now() - start_).count();
    }

    long long elapsed_ms() const {
        return std::chrono::duration_cast<std::chrono::milliseconds>(
            clock::now() - start_).count();
    }

    double elapsed_sec() const {
        return std::chrono::duration<double>(
            clock::now() - start_).count();
    }

    void reset() { start_ = clock::now(); }

    friend std::ostream& operator<<(std::ostream& os, const Timer& t) {
        os << "[Timer] " << t.elapsed_ms() << "ms";
        return os;
    }

private:
    std::chrono::time_point<clock> start_;
};

// RAII scoped timer — prints elapsed on destruction
struct ScopedTimer {
    explicit ScopedTimer(const std::string& label)
        : label_(label) {}

    ~ScopedTimer() {
        std::cout << "[Timer] " << label_
                  << " : " << timer_.elapsed_ms() << "ms\n";
    }

private:
    std::string label_;
    Timer       timer_;
};

} // namespace cpp_final_project
