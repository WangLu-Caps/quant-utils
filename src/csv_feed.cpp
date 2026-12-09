#include "quant/csv_feed.hpp"

#include <sstream>
#include <stdexcept>

namespace quant {

CsvFeed::CsvFeed(const std::string& path) : in_(path) {
    if (!in_.is_open()) {
        throw std::runtime_error("CsvFeed: cannot open file: " + path);
    }
    std::string header;
    std::getline(in_, header);  // skip the header line
}

std::optional<Bar> CsvFeed::next() {
    std::string line;
    if (!std::getline(in_, line)) {
        return std::nullopt;  // end of file
    }
    if (line.empty()) {
        return std::nullopt;
    }

    std::istringstream ss(line);
    std::string token;
    Bar bar;

    std::getline(ss, token, ',');
    bar.timestamp = std::stoll(token);
    std::getline(ss, token, ',');
    bar.open = std::stod(token);
    std::getline(ss, token, ',');
    bar.high = std::stod(token);
    std::getline(ss, token, ',');
    bar.low = std::stod(token);
    std::getline(ss, token, ',');
    bar.close = std::stod(token);
    std::getline(ss, token, ',');
    bar.volume = std::stoll(token);

    return bar;
}

} // namespace quant
