#pragma once

#include <cstddef>
#include <cstdint>
#include <random>

#include "quant/feed.hpp"
#include "quant/types.hpp"

namespace quant {

/// \brief Adapter: a simulated market feed.
///
/// Generates a stream of OHLCV \ref Bar objects via geometric Brownian motion
/// with a fixed seed, so the whole run is reproducible. This is the "simulated
/// real-time data stream" feeding the engine — no external network or files
/// are needed, which keeps the project self-contained and runnable anywhere.
class SimulatedFeed : public PriceFeed {
public:
    struct Config {
        double initial_price = 100.0;      ///< Starting price.
        double drift = 0.0;                ///< Per-bar drift of log price.
        double volatility = 0.02;          ///< Per-bar volatility of log price.
        std::int64_t bar_interval_ms = 60000;  ///< Bar length, ms.
        std::int64_t base_volume = 1000;   ///< Typical per-bar volume.
        std::uint64_t seed = 42;           ///< RNG seed (reproducibility).
    };

    /// \brief Construct with the default configuration.
    explicit SimulatedFeed(std::size_t num_bars);

    /// \brief Construct with an explicit configuration.
    SimulatedFeed(std::size_t num_bars, Config config);

    std::optional<Bar> next() override;

private:
    std::size_t remaining_;
    Config cfg_;
    std::mt19937_64 rng_;
    std::normal_distribution<double> norm_;
    std::int64_t timestamp_ = 0;
    double last_close_;
};

} // namespace quant
