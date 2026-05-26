#pragma once

#include "core/bar.hpp"
#include "data/bar_iterator.hpp"
#include <string>
#include <vector>
#include <filesystem>
#include <future>
#include <ostream>

namespace cpp_final_project {

// ─── CSVLoader ────────────────────────────────────────────────────
// Loads OHLCV data from a CSV file into a BarSeries
// Uses std::filesystem
// Uses std::future/std::async

struct CSVLoader {

    // Load a single CSV file synchronously
    // Returns a BarSeries ready to iterate
    static BarSeries load(const std::filesystem::path& path, const Symbol& symbol);

    // Load multiple CSV files concurrently using futures
    // Each file gets its own async task
    static std::vector<BarSeries> load_async( const std::vector<std::filesystem::path>& paths, const std::vector<Symbol>& symbols);

    // Custom stream output
    friend std::ostream& operator<<(std::ostream& os, const CSVLoader&) { os << "[CSVLoader]"; return os;}

private:
    // Parse a single line of CSV into a Bar
    static Bar parse_line(const std::string& line, const Symbol& symbol);

    // Parse a timestamp string into a Timestamp
    static Timestamp parse_timestamp(const std::string& ts);
};

} // namespace cpp_final_project