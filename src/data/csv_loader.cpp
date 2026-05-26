#include "data/csv_loader.hpp"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <algorithm>
#include <future>

namespace cpp_final_project {

// ─── load ─────────────────────────────────────────────────────────
BarSeries CSVLoader::load(const std::filesystem::path& path,
                          const Symbol& symbol) {
    if (!std::filesystem::exists(path))
        throw std::runtime_error("File not found: " + path.string());

    std::ifstream file(path);
    if (!file.is_open())
        throw std::runtime_error("Cannot open: " + path.string());

    std::vector<Bar> bars;
    std::string line;

    // Skip header row
    std::getline(file, line);

    while (std::getline(file, line)) {
        if (line.empty()) continue;
        bars.push_back(parse_line(line, symbol));
    }

    return BarSeries(std::move(bars));
}

// ─── load_async ───────────────────────────────────────────────────
// Launches each file load on its own thread using std::async
// Each call returns a std::future<BarSeries>
std::vector<BarSeries> CSVLoader::load_async(
        const std::vector<std::filesystem::path>& paths,
        const std::vector<Symbol>& symbols) {

    std::vector<std::future<BarSeries>> futures;

    for (size_t i = 0; i < paths.size(); ++i) {
        // std::launch::async forces immediate launch on new thread
        futures.push_back(
            std::async(std::launch::async,
                       CSVLoader::load,
                       paths[i],
                       symbols[i])
        );
    }

    // .get() blocks until each future is ready
    std::vector<BarSeries> results;
    for (auto& f : futures)
        results.push_back(f.get());

    return results;
}

// ─── parse_line ───────────────────────────────────────────────────
Bar CSVLoader::parse_line(const std::string& line,
                          const Symbol& symbol) {
    std::istringstream ss(line);
    std::string token;
    std::vector<std::string> tokens;

    while (std::getline(ss, token, ','))
        tokens.push_back(token);

    if (tokens.size() < 6)
        throw std::runtime_error("Malformed CSV line: " + line);

    Bar bar;
    bar.symbol    = symbol;
    bar.timestamp = parse_timestamp(tokens[0]);
    bar.open      = std::stod(tokens[1]);
    bar.high      = std::stod(tokens[2]);
    bar.low       = std::stod(tokens[3]);
    bar.close     = std::stod(tokens[4]);
    bar.volume    = static_cast<Volume>(std::stoul(tokens[5]));

    return bar;
}

// ─── parse_timestamp ──────────────────────────────────────────────
Timestamp CSVLoader::parse_timestamp(const std::string& ts) {
    std::tm tm{};
    std::istringstream ss(ts);
    ss >> std::get_time(&tm, "%Y-%m-%d");
    std::time_t t = std::mktime(&tm);
    return std::chrono::system_clock::from_time_t(t);
}

} // namespace cpp_final_project
