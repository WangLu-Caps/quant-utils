#pragma once

#include <cstdint>

namespace quant {

/// \brief A single OHLCV bar (candle) of market data, e.g. one minute of trading.
///
/// Prices are stored as \c double for simplicity; the trade-off against
/// integer "price steps" is documented in docs/adr/ADR-0003 (prices as double).
struct Bar {
    std::int64_t timestamp = 0;  ///< Start of the bar, milliseconds since epoch.
    double open = 0.0;           ///< Opening price.
    double high = 0.0;           ///< Highest price during the bar.
    double low = 0.0;            ///< Lowest price during the bar.
    double close = 0.0;          ///< Closing price.
    std::int64_t volume = 0;     ///< Traded volume (number of contracts).
};

/// \brief A single tick (trade) of market data.
///
/// The simulated feed produces \c Bar objects; \c Tick is kept for
/// completeness and for future low-granularity feeds.
struct Tick {
    std::int64_t timestamp = 0;  ///< Timestamp, milliseconds since epoch.
    double price = 0.0;          ///< Trade price.
    std::int64_t volume = 0;     ///< Trade volume.
};

} // namespace quant
