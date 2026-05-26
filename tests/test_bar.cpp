#include "core/bar.hpp"
#include "core/types.hpp"
#include <cassert>
#include <iostream>
#include <sstream>

using namespace cpp_final_project;

void test_bar_helpers() {
    Bar b;
    b.symbol = "AAPL";
    b.open   = 100.0;
    b.high   = 110.0;
    b.low    = 90.0;
    b.close  = 105.0;
    b.volume = 1000000;

    assert(b.mid()        == 100.0);
    assert(b.spread()     == 20.0);
    assert(b.is_bullish() == true);
    assert(b.is_bearish() == false);

    std::cout << "PASS: test_bar_helpers\n";
}

void test_bar_bearish() {
    Bar b;
    b.open  = 110.0;
    b.close = 100.0;
    b.high  = 115.0;
    b.low   = 95.0;

    assert(b.is_bearish() == true);
    assert(b.is_bullish() == false);

    std::cout << "PASS: test_bar_bearish\n";
}

void test_bar_stream_output() {
    Bar b;
    b.symbol = "AAPL";
    b.open   = 150.0;
    b.high   = 155.0;
    b.low    = 148.0;
    b.close  = 152.0;
    b.volume = 500000;

    std::ostringstream oss;
    oss << b;
    std::string output = oss.str();

    // Check key parts are in the output
    assert(output.find("AAPL")  != std::string::npos);
    assert(output.find("150")   != std::string::npos);
    assert(output.find("152")   != std::string::npos);

    std::cout << "PASS: test_bar_stream_output\n";
}

int main() {
    std::cout << "=== Bar Tests ===\n";
    test_bar_helpers();
    test_bar_bearish();
    test_bar_stream_output();
    std::cout << "All bar tests passed!\n\n";
    return 0;
}