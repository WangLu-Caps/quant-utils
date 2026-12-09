#include "quant/simulated_feed.hpp"

#include <algorithm>
#include <cmath>

namespace quant {

SimulatedFeed::SimulatedFeed(std::size_t num_bars)
    : SimulatedFeed(num_bars, Config{}) {}

SimulatedFeed::SimulatedFeed(std::size_t num_bars, Config config)
    : remaining_(num_bars),
      cfg_(config),
      rng_(config.seed),
      norm_(0.0, 1.0),
      timestamp_(0),
      last_close_(config.initial_price) {}

std::optional<Bar> SimulatedFeed::next() {
    if (remaining_ == 0) {
        return std::nullopt;
    }
    --remaining_;

    const double v = cfg_.volatility;
    const double z = norm_(rng_);
    const double open = last_close_;
    const double close =
        open * std::exp((cfg_.drift - 0.5 * v * v) + v * z);

    const double hi = std::max(open, close);
    const double lo = std::min(open, close);
    const double wiggle = 0.002 * open;
    const std::int64_t volume =
        cfg_.base_volume + static_cast<std::int64_t>(rng_() % 2000);

    Bar bar;
    bar.timestamp = timestamp_;
    bar.open = open;
    bar.high = hi + wiggle;
    bar.low = lo - wiggle;
    bar.close = close;
    bar.volume = volume;

    timestamp_ += cfg_.bar_interval_ms;
    last_close_ = close;
    return bar;
}

} // namespace quant
