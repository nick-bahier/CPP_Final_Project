#include "strategy/indicators/sma.hpp"
#include "strategy/indicators/ema.hpp"
#include "strategy/indicators/rsi.hpp"
#include <cassert>
#include <iostream>
#include <cmath>

using namespace cpp_final_project;

// Helper — compare doubles with tolerance
bool approx(double a, double b, double tol = 0.01) {
    return std::abs(a - b) < tol;
}

// ─── SMA Tests ────────────────────────────────────────────────────
void test_sma_not_ready_initially() {
    SMA<double> sma(3);
    assert(!sma.ready());
    std::cout << "PASS: test_sma_not_ready_initially\n";
}

void test_sma_ready_after_period() {
    SMA<double> sma(3);
    sma.update(10.0);
    sma.update(20.0);
    assert(!sma.ready());
    sma.update(30.0);
    assert(sma.ready());
    std::cout << "PASS: test_sma_ready_after_period\n";
}

void test_sma_correct_value() {
    SMA<double> sma(3);
    sma.update(10.0);
    sma.update(20.0);
    sma.update(30.0);
    // SMA(3) of [10, 20, 30] = 20.0
    assert(approx(sma.value(), 20.0));
    std::cout << "PASS: test_sma_correct_value\n";
}

void test_sma_sliding_window() {
    SMA<double> sma(3);
    sma.update(10.0);
    sma.update(20.0);
    sma.update(30.0);
    sma.update(40.0);
    // Window is now [20, 30, 40] = 30.0
    assert(approx(sma.value(), 30.0));
    std::cout << "PASS: test_sma_sliding_window\n";
}

void test_sma_reset() {
    SMA<double> sma(3);
    sma.update(10.0);
    sma.update(20.0);
    sma.update(30.0);
    assert(sma.ready());
    sma.reset();
    assert(!sma.ready());
    assert(sma.count() == 0);
    std::cout << "PASS: test_sma_reset\n";
}

// ─── EMA Tests ────────────────────────────────────────────────────
void test_ema_not_ready_initially() {
    EMA<double> ema(5);
    assert(!ema.ready());
    std::cout << "PASS: test_ema_not_ready_initially\n";
}

void test_ema_ready_after_period() {
    EMA<double> ema(3);
    ema.update(10.0);
    ema.update(20.0);
    assert(!ema.ready());
    ema.update(30.0);
    assert(ema.ready());
    std::cout << "PASS: test_ema_ready_after_period\n";
}

void test_ema_weights_recent_more() {
    // Feed same values to SMA and EMA
    // Then add a spike — EMA should react faster
    SMA<double> sma(5);
    EMA<double> ema(5);

    for (double p : {100.0, 100.0, 100.0, 100.0, 100.0}) {
        sma.update(p);
        ema.update(p);
    }

    // Both should be 100 at this point
    assert(approx(sma.value(), 100.0));
    assert(approx(ema.value(), 100.0));

    // Now add a spike
    sma.update(200.0);
    ema.update(200.0);

    // EMA should be higher than SMA — weights recent price more
    assert(ema.value() > sma.value());
    std::cout << "PASS: test_ema_weights_recent_more\n";
}

void test_ema_reset() {
    EMA<double> ema(3);
    ema.update(10.0);
    ema.update(20.0);
    ema.update(30.0);
    assert(ema.ready());
    ema.reset();
    assert(!ema.ready());
    assert(ema.count() == 0);
    std::cout << "PASS: test_ema_reset\n";
}

// ─── RSI Tests ────────────────────────────────────────────────────
void test_rsi_not_ready_initially() {
    RSI<double> rsi(14);
    assert(!rsi.ready());
    std::cout << "PASS: test_rsi_not_ready_initially\n";
}

void test_rsi_overbought_on_strong_uptrend() {
    RSI<double> rsi(14);
    // Feed 20 bars of pure up moves
    double price = 100.0;
    for (int i = 0; i < 20; ++i) {
        price += 2.0;
        rsi.update(price);
    }
    assert(rsi.ready());
    assert(rsi.is_overbought());
    assert(rsi.value() > 70.0);
    std::cout << "PASS: test_rsi_overbought_on_strong_uptrend\n";
}

void test_rsi_oversold_on_strong_downtrend() {
    RSI<double> rsi(14);
    // Feed 20 bars of pure down moves
    double price = 100.0;
    for (int i = 0; i < 20; ++i) {
        price -= 2.0;
        rsi.update(price);
    }
    assert(rsi.ready());
    assert(rsi.is_oversold());
    assert(rsi.value() < 30.0);
    std::cout << "PASS: test_rsi_oversold_on_strong_downtrend\n";
}

void test_rsi_neutral_on_flat() {
    RSI<double> rsi(14);
    // Feed alternating up/down moves
    double price = 100.0;
    for (int i = 0; i < 30; ++i) {
        price += (i % 2 == 0) ? 1.0 : -1.0;
        rsi.update(price);
    }
    assert(rsi.ready());
    assert(rsi.is_neutral());
    std::cout << "PASS: test_rsi_neutral_on_flat\n";
}

int main() {
    std::cout << "=== SMA Tests ===\n";
    test_sma_not_ready_initially();
    test_sma_ready_after_period();
    test_sma_correct_value();
    test_sma_sliding_window();
    test_sma_reset();

    std::cout << "\n=== EMA Tests ===\n";
    test_ema_not_ready_initially();
    test_ema_ready_after_period();
    test_ema_weights_recent_more();
    test_ema_reset();

    std::cout << "\n=== RSI Tests ===\n";
    test_rsi_not_ready_initially();
    test_rsi_overbought_on_strong_uptrend();
    test_rsi_oversold_on_strong_downtrend();
    test_rsi_neutral_on_flat();


    std::cout << "\nAll indicator tests passed!\n";
    return 0;
}