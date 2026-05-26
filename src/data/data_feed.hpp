#pragma once

#include "core/bar.hpp"
#include "core/concepts.hpp"
#include "data/bar_iterator.hpp"
#include "data/csv_loader.hpp"
#include <optional>
#include <filesystem>

namespace cpp_final_project {

// ─── DataFeed ─────────────────────────────────────────────────────
// Wraps a BarSeries and feeds bars one at a time to the engine
// This is the abstraction between raw data and the event system
//
// Satisfies the IsDataFeed concept we defined in concepts.hpp:
//   - next()     returns the next Bar
//   - has_next() returns true if more bars exist
//   - reset()    goes back to the beginning

struct DataFeed {

    // Construct from an already loaded BarSeries
    explicit DataFeed(BarSeries series) : series_(std::move(series)) , current_(series_.begin()) {}

    // Construct directly from a CSV file — convenience constructor
    // Uses CSVLoader under the hood
    DataFeed(const std::filesystem::path& path, const Symbol& symbol) : DataFeed(CSVLoader::load(path, symbol)) {}

    // ── Core interface  ─────────────

    // Returns the next bar and advances the cursor
    // std::optional — no bar available returns nullopt
    std::optional<Bar> next() {
        if (!has_next())
            return std::nullopt;
        return *current_++;
    }

    // True if more bars are available
    bool has_next() const {
        return current_ != series_.end();
    }

    // Reset cursor to the beginning
    // Used when re-running a backtest with different parameters
    void reset() {
        current_ = series_.begin();
    }

    // ── Metadata ──────────────────────────────────────────────────
    size_t total_bars()     const { return series_.size(); }
    size_t remaining_bars() const { return series_.end() - current_; }
    size_t bars_consumed()  const { return current_ - series_.begin(); }

    // Peek at current bar without consuming it
    std::optional<Bar> peek() const {
        if (!has_next()) return std::nullopt;
        return *current_;
    }

    // ── Direct access ─────────────────────────────────────────────
    const Bar& front() const { return series_.front(); }
    const Bar& back()  const { return series_.back();  }

    // ── STL range interface ───────────────────────────────────────
    BarIterator begin() const { return series_.begin(); }
    BarIterator end()   const { return series_.end();   }

    // ── Custom stream output  ─────────
    friend std::ostream& operator<<(std::ostream& os, const DataFeed& df) {
            os << "[DataFeed] "
               << "total: "     << df.total_bars()    << " bars | "
               << "consumed: "  << df.bars_consumed()  << " | "
               << "remaining: " << df.remaining_bars();
            return os;
    }

private:
    BarSeries   series_;
    BarIterator current_;
};

// ─── MultiDataFeed ────────────────────────────────────────────────
// Manages multiple DataFeeds — one per symbol
// Uses async loading from CSVLoader for concurrency topic
struct MultiDataFeed {

    // Load multiple symbols concurrently
    // std::future/std::async under the hood in CSVLoader
    MultiDataFeed(
            const std::vector<std::filesystem::path>& paths,
            const std::vector<Symbol>& symbols)
            {
            auto series = CSVLoader::load_async(paths, symbols);
            for (size_t i = 0; i < symbols.size(); ++i)
                feeds_.emplace_back(std::move(series[i]));
            }
    // Get feed for a specific symbol by index
    DataFeed& operator[](size_t i) { return feeds_[i]; }

    size_t size() const { return feeds_.size(); }

    // Reset all feeds
    void reset_all() {
        for (auto& f : feeds_) f.reset();
    }

    // Custom stream output
    friend std::ostream& operator<<(std::ostream& os, const MultiDataFeed& mdf) {
            os << "[MultiDataFeed] " << mdf.feeds_.size() << " symbols";
            return os;
        }

private:
    std::vector<DataFeed> feeds_;
};

} // namespace cpp_final_project