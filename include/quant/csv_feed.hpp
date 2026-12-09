#pragma once

#include <fstream>
#include <string>

#include "quant/feed.hpp"
#include "quant/types.hpp"

namespace quant {

/// \brief Adapter: reads a stream of bars from a CSV file.
///
/// Expected format: a header line `timestamp,open,high,low,close,volume`
/// followed by one bar per line, e.g.:
/// \code
/// timestamp,open,high,low,close,volume
/// 0,100.0,102.0,98.0,101.0,1000
/// 60000,101.0,103.0,99.0,102.0,1200
/// \endcode
///
/// This is the "files with timestamps" data source from the project spec
/// (lecture 10); the simulated feed is the "generator" alternative.
class CsvFeed : public PriceFeed {
public:
    /// \brief Open \p path for reading. Throws std::runtime_error on failure.
    explicit CsvFeed(const std::string& path);

    std::optional<Bar> next() override;

private:
    std::ifstream in_;
};

} // namespace quant
