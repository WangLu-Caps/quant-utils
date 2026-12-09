#pragma once

#include <cstddef>
#include <optional>

#include "quant/ring_buffer.hpp"
#include "quant/types.hpp"
#include "quant/welford.hpp"

namespace quant {

/// \defgroup indicators Technical indicators
///
/// A small TA-Lib-like library of ~20 streaming technical indicators.
///
/// All indicators follow the same contract:
/// - feed one \ref Bar at a time with `push(bar)`;
/// - query the current value with `value()`.
///
/// `value()` returns `std::nullopt` until enough bars have been fed
/// (e.g. before the first window is full), which makes "not ready" explicit
/// instead of relying on magic NaN values.

// ---------------------------------------------------------------------------
// Trend / overlap
// ---------------------------------------------------------------------------

/// \brief Simple Moving Average over the last \p window closes.
class Sma {
public:
    explicit Sma(std::size_t window);
    void push(double value);
    void push(const Bar& bar);
    std::optional<double> value() const;

private:
    RollingStats stats_;
};

/// \brief Exponential Moving Average with smoothing \f$\alpha = 2/(n+1)\f$.
///
/// Seeded with the first close price.
class Ema {
public:
    explicit Ema(std::size_t period);
    void push(double value);
    void push(const Bar& bar);
    std::optional<double> value() const;

private:
    double alpha_;
    bool seeded_ = false;
    double value_ = 0.0;
};

/// \brief Weighted Moving Average: weights 1..n, newest observation weighted n.
class Wma {
public:
    explicit Wma(std::size_t window);
    void push(const Bar& bar);
    std::optional<double> value() const;

private:
    RingBuffer<double> buf_;
};

// ---------------------------------------------------------------------------
// Momentum
// ---------------------------------------------------------------------------

/// \brief Relative Strength Index (Wilder's smoothing).
class Rsi {
public:
    explicit Rsi(std::size_t period);
    void push(const Bar& bar);
    std::optional<double> value() const;

private:
    std::size_t period_;
    double prev_close_ = 0.0;
    bool has_prev_ = false;
    double avg_gain_ = 0.0;
    double avg_loss_ = 0.0;
    std::size_t count_ = 0;
};

/// \brief Moving Average Convergence/Divergence with its signal line and histogram.
class Macd {
public:
    struct Result {
        double macd = 0.0;       ///< fast EMA - slow EMA.
        double signal = 0.0;     ///< EMA of the MACD line.
        double histogram = 0.0;  ///< MACD - signal.
    };

    Macd(std::size_t fast = 12, std::size_t slow = 26, std::size_t signal = 9);
    void push(const Bar& bar);
    std::optional<Result> value() const;

private:
    Ema fast_;
    Ema slow_;
    Ema signal_;
    std::size_t slow_period_;
    std::size_t bars_ = 0;
    Result value_{};
};

/// \brief Stochastic oscillator: raw %K and smoothed %D.
class StochasticOscillator {
public:
    struct Result {
        double k = 0.0;  ///< Raw %K (optionally smoothed).
        double d = 0.0;  ///< Smoothed %D = SMA of %K.
    };

    explicit StochasticOscillator(std::size_t period = 14,
                                  std::size_t k_smooth = 3,
                                  std::size_t d_smooth = 3);
    void push(const Bar& bar);
    std::optional<Result> value() const;

private:
    std::size_t period_;
    RingBuffer<double> highs_;
    RingBuffer<double> lows_;
    Sma k_sma_;
    Sma d_sma_;
};

/// \brief Rate of Change, in percent: 100 * (close - close[n]) / close[n].
class Roc {
public:
    explicit Roc(std::size_t period);
    void push(const Bar& bar);
    std::optional<double> value() const;

private:
    std::size_t period_;
    RingBuffer<double> buf_;
};

/// \brief Momentum: close - close[n].
class Momentum {
public:
    explicit Momentum(std::size_t period);
    void push(const Bar& bar);
    std::optional<double> value() const;

private:
    std::size_t period_;
    RingBuffer<double> buf_;
};

/// \brief Williams %R: -100 * (highest_high - close) / (highest_high - lowest_low).
class WilliamsR {
public:
    explicit WilliamsR(std::size_t period = 14);
    void push(const Bar& bar);
    std::optional<double> value() const;

private:
    std::size_t period_;
    RingBuffer<double> highs_;
    RingBuffer<double> lows_;
    double last_close_ = 0.0;
};

/// \brief Commodity Channel Index over the typical price (H+L+C)/3.
class Cci {
public:
    explicit Cci(std::size_t period = 20);
    void push(const Bar& bar);
    std::optional<double> value() const;

private:
    std::size_t period_;
    RingBuffer<double> tp_;  // typical prices
};

// ---------------------------------------------------------------------------
// Volatility
// ---------------------------------------------------------------------------

/// \brief True Range of the current bar vs. the previous close.
class TrueRange {
public:
    void push(const Bar& bar);
    std::optional<double> value() const;

private:
    double prev_close_ = 0.0;
    bool has_prev_ = false;
    double value_ = 0.0;
};

/// \brief Average True Range (Wilder's smoothing).
class Atr {
public:
    explicit Atr(std::size_t period = 14);
    void push(const Bar& bar);
    std::optional<double> value() const;

private:
    TrueRange tr_;
    std::size_t period_;
    double value_ = 0.0;
    std::size_t count_ = 0;
};

/// \brief Bollinger Bands: middle = SMA, upper/lower = middle +/- k * sigma.
class BollingerBands {
public:
    struct Result {
        double middle = 0.0;
        double upper = 0.0;
        double lower = 0.0;
    };

    BollingerBands(std::size_t period = 20, double k = 2.0);
    void push(const Bar& bar);
    std::optional<Result> value() const;

private:
    RollingStats stats_;
    double k_;
};

/// \brief One-pass rolling variance over the last \p window closes (population).
///
/// Uses \ref RollingStats; see \ref WelfordRunningStats for the cumulative
/// Welford variant and docs/adr/ADR-0001 for the trade-off.
class RollingVariance {
public:
    explicit RollingVariance(std::size_t window);
    void push(const Bar& bar);
    std::optional<double> value() const;

private:
    RollingStats stats_;
};

/// \brief One-pass rolling standard deviation over the last \p window closes.
class RollingStdDev {
public:
    explicit RollingStdDev(std::size_t window);
    void push(const Bar& bar);
    std::optional<double> value() const;

private:
    RollingStats stats_;
};

/// \brief Annualized historical volatility of log returns over the last \p period bars.
class HistoricalVolatility {
public:
    explicit HistoricalVolatility(std::size_t period = 20,
                                  double periods_per_year = 252.0);
    void push(const Bar& bar);
    std::optional<double> value() const;

private:
    std::size_t period_;
    double periods_per_year_;
    double prev_close_ = 0.0;
    bool has_prev_ = false;
    RollingStats logret_stats_;
};

// ---------------------------------------------------------------------------
// Volume
// ---------------------------------------------------------------------------

/// \brief On-Balance Volume: cumulative signed volume by up/down closes.
class Obv {
public:
    void push(const Bar& bar);
    std::optional<double> value() const;

private:
    double prev_close_ = 0.0;
    bool has_prev_ = false;
    double value_ = 0.0;
};

/// \brief Volume-Weighted Average Price (cumulative).
class Vwap {
public:
    void push(const Bar& bar);
    std::optional<double> value() const;

private:
    double pv_sum_ = 0.0;  // sum of typical_price * volume
    double v_sum_ = 0.0;   // sum of volume
};

// ---------------------------------------------------------------------------
// Returns
// ---------------------------------------------------------------------------

/// \brief Simple (arithmetic) period return: (close - prev_close) / prev_close.
class SimpleReturns {
public:
    void push(const Bar& bar);
    std::optional<double> value() const;

private:
    double prev_close_ = 0.0;
    bool has_prev_ = false;
    bool ready_ = false;
    double value_ = 0.0;
};

/// \brief Logarithmic return: ln(close / prev_close).
class LogReturns {
public:
    void push(const Bar& bar);
    std::optional<double> value() const;

private:
    double prev_close_ = 0.0;
    bool has_prev_ = false;
    bool ready_ = false;
    double value_ = 0.0;
};

} // namespace quant
