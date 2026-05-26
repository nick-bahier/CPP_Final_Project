#include "data/csv_loader.hpp"
#include "data/data_feed.hpp"
#include "data/bar_iterator.hpp"
#include "core/bar.hpp"
#include <cassert>
#include <iostream>
#include <fstream>
#include <filesystem>
#include <cmath>

using namespace cpp_final_project;

bool approx(double a, double b, double tol = 0.01) {
    return std::abs(a - b) < tol;
}

// ─── Helper — write a temp CSV file ──────────────────────────────
std::filesystem::path write_test_csv() {
    auto path = std::filesystem::temp_directory_path() / "test_cpp_final_project.csv";
    std::ofstream f(path);
    f << "date,open,high,low,close,volume\n";
    f << "2024-01-01,100.0,110.0,90.0,105.0,1000000\n";
    f << "2024-01-02,105.0,115.0,95.0,110.0,2000000\n";
    f << "2024-01-03,110.0,120.0,100.0,108.0,1500000\n";
    f << "2024-01-04,108.0,118.0,98.0,115.0,1800000\n";
    f << "2024-01-05,115.0,125.0,105.0,120.0,2200000\n";
    return path;
}

// ─── CSVLoader Tests ──────────────────────────────────────────────

void test_csv_loads_correct_bar_count() {
    auto path = write_test_csv();
    BarSeries series = CSVLoader::load(path, "TEST");
    assert(series.size() == 5);
    std::cout << "PASS: test_csv_loads_correct_bar_count\n";
}

void test_csv_loads_correct_prices() {
    auto path = write_test_csv();
    BarSeries series = CSVLoader::load(path, "TEST");

    // Check first bar
    assert(approx(series[0].open,  100.0));
    assert(approx(series[0].high,  110.0));
    assert(approx(series[0].low,    90.0));
    assert(approx(series[0].close, 105.0));
    assert(series[0].volume == 1000000);
    std::cout << "PASS: test_csv_loads_correct_prices\n";
}

void test_csv_loads_correct_symbol() {
    auto path = write_test_csv();
    BarSeries series = CSVLoader::load(path, "TEST");

    for (size_t i = 0; i < series.size(); ++i)
        assert(series[i].symbol == "TEST");

    std::cout << "PASS: test_csv_loads_correct_symbol\n";
}

void test_csv_last_bar_correct() {
    auto path = write_test_csv();
    BarSeries series = CSVLoader::load(path, "TEST");

    assert(approx(series.back().open,  115.0));
    assert(approx(series.back().close, 120.0));
    assert(series.back().volume == 2200000);
    std::cout << "PASS: test_csv_last_bar_correct\n";
}

void test_csv_nonexistent_file_throws() {
    bool threw = false;
    try {
        CSVLoader::load("nonexistent_file.csv", "TEST");
    } catch (const std::exception&) {
        threw = true;
    }
    assert(threw);
    std::cout << "PASS: test_csv_nonexistent_file_throws\n";
}

// ─── DataFeed Tests ───────────────────────────────────────────────

void test_feed_total_bars() {
    auto path = write_test_csv();
    DataFeed feed(path, "TEST");
    assert(feed.total_bars() == 5);
    std::cout << "PASS: test_feed_total_bars\n";
}

void test_feed_has_next() {
    auto path = write_test_csv();
    DataFeed feed(path, "TEST");
    assert(feed.has_next());
    std::cout << "PASS: test_feed_has_next\n";
}

void test_feed_next_advances() {
    auto path = write_test_csv();
    DataFeed feed(path, "TEST");

    size_t count = 0;
    while (feed.has_next()) {
        feed.next();
        count++;
    }
    assert(count == 5);
    assert(!feed.has_next());
    std::cout << "PASS: test_feed_next_advances\n";
}

void test_feed_reset() {
    auto path = write_test_csv();
    DataFeed feed(path, "TEST");

    // Consume all bars
    while (feed.has_next()) feed.next();
    assert(!feed.has_next());

    // Reset and consume again
    feed.reset();
    assert(feed.has_next());
    assert(feed.bars_consumed() == 0);
    std::cout << "PASS: test_feed_reset\n";
}

void test_feed_range_for_loop() {
    auto path = write_test_csv();
    DataFeed feed(path, "TEST");

    size_t count = 0;
    for (const auto& bar : feed) {
        assert(bar.symbol == "TEST");
        count++;
    }
    assert(count == 5);
    std::cout << "PASS: test_feed_range_for_loop\n";
}

// ─── BarIterator Tests ────────────────────────────────────────────

void test_iterator_stl_algorithms() {
    auto path = write_test_csv();
    DataFeed feed(path, "TEST");

    // std::max_element works because BarIterator is random access
    auto max_it = std::max_element(
            feed.begin(), feed.end(),
            [](const Bar& a, const Bar& b) {
                return a.close < b.close;
            });

    assert(approx(max_it->close, 120.0));
    std::cout << "PASS: test_iterator_stl_algorithms\n";
}

void test_iterator_distance() {
    auto path = write_test_csv();
    DataFeed feed(path, "TEST");

    auto dist = feed.end() - feed.begin();
    assert(dist == 5);
    std::cout << "PASS: test_iterator_distance\n";
}

void test_async_load() {
    auto path = write_test_csv();

    std::vector<std::filesystem::path> paths  = { path, path };
    std::vector<Symbol>                symbols = { "A", "B" };

    // Load two feeds concurrently using futures
    auto results = CSVLoader::load_async(paths, symbols);

    assert(results.size() == 2);
    assert(results[0].size() == 5);
    assert(results[1].size() == 5);
    assert(results[0][0].symbol == "A");
    assert(results[1][0].symbol == "B");
    std::cout << "PASS: test_async_load\n";
}

int main() {
    std::cout << "=== CSVLoader Tests ===\n";
    test_csv_loads_correct_bar_count();
    test_csv_loads_correct_prices();
    test_csv_loads_correct_symbol();
    test_csv_last_bar_correct();
    test_csv_nonexistent_file_throws();

    std::cout << "\n=== DataFeed Tests ===\n";
    test_feed_total_bars();
    test_feed_has_next();
    test_feed_next_advances();
    test_feed_reset();
    test_feed_range_for_loop();

    std::cout << "\n=== BarIterator Tests ===\n";
    test_iterator_stl_algorithms();
    test_iterator_distance();
    test_async_load();

    std::cout << "\nAll CSV loader tests passed!\n";
    return 0;
}