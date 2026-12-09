#include "quant/indicators.hpp"

#include <algorithm>
#include <cmath>

namespace quant {

namespace {

double min_of(const RingBuffer<double>& buf) {
    double m = buf[0];
    for (std::size_t i = 1; i < buf.size(); ++i) {
        m = std::min(m, buf[i]);
    }
    return m;
}

double max_of(const RingBuffer<double>& buf) {
    double m = buf[0];
    for (std::size_t i = 1; i < buf.size(); ++i) {
        m = std::max(m, buf[i]);
    }
    return m;
}

} // namespace

// ---------------------------------------------------------------------------
// Trend / overlap
// ---------------------------------------------------------------------------

Sma::Sma(std::size_t window) : stats_(window) {}

void Sma::push(double value) { stats_.push(value); }

void Sma::push(const Bar& bar) { push(bar.close); }

std::optional<double> Sma::value() const {
    return stats_.full() ? std::optional<double>(stats_.mean()) : std::nullopt;
}

Ema::Ema(std::size_t period) : alpha_(2.0 / (static_cast<double>(period) + 1.0)) {}

void Ema::push(double value) {
    if (!seeded_) {
        value_ = value;
        seeded_ = true;
    } else {
        value_ = alpha_ * value + (1.0 - alpha_) * value_;
    }
}

void Ema::push(const Bar& bar) { push(bar.close); }

std::optional<double> Ema::value() const {
    return seeded_ ? std::optional<double>(value_) : std::nullopt;
}

Wma::Wma(std::size_t window) : buf_(window) {}

void Wma::push(const Bar& bar) { buf_.push(bar.close); }

std::optional<double> Wma::value() const {
    if (!buf_.full()) {
        return std::nullopt;
    }
    const std::size_t n = buf_.size();
    double num = 0.0;
    std::size_t denom = 0;
    for (std::size_t i = 0; i < n; ++i) {
        const std::size_t w = i + 1;  // oldest weight 1, newest weight n
        num += static_cast<double>(w) * buf_[i];
        denom += w;
    }
    return num / static_cast<double>(denom);
}

// ---------------------------------------------------------------------------
// Momentum
// ---------------------------------------------------------------------------

Rsi::Rsi(std::size_t period) : period_(period) {}

void Rsi::push(const Bar& bar) {
    if (!has_prev_) {
        prev_close_ = bar.close;
        has_prev_ = true;
        return;
    }
    const double change = bar.close - prev_close_;
    prev_close_ = bar.close;
    const double gain = std::max(change, 0.0);
    const double loss = std::max(-change, 0.0);

    if (count_ < period_) {
        avg_gain_ += gain;
        avg_loss_ += loss;
        ++count_;
        if (count_ == period_) {
            avg_gain_ /= static_cast<double>(period_);
            avg_loss_ /= static_cast<double>(period_);
        }
    } else {
        avg_gain_ = (avg_gain_ * (static_cast<double>(period_) - 1.0) + gain) /
                    static_cast<double>(period_);
        avg_loss_ = (avg_loss_ * (static_cast<double>(period_) - 1.0) + loss) /
                    static_cast<double>(period_);
    }
}

std::optional<double> Rsi::value() const {
    if (count_ < period_) {
        return std::nullopt;
    }
    if (avg_loss_ == 0.0) {
        return 100.0;
    }
    const double rs = avg_gain_ / avg_loss_;
    return 100.0 - 100.0 / (1.0 + rs);
}

Macd::Macd(std::size_t fast, std::size_t slow, std::size_t signal)
    : fast_(fast), slow_(slow), signal_(signal), slow_period_(slow) {}

void Macd::push(const Bar& bar) {
    ++bars_;
    fast_.push(bar);
    slow_.push(bar);

    const auto f = fast_.value();
    const auto s = slow_.value();
    if (!f || !s) {
        return;
    }
    value_.macd = *f - *s;
    signal_.push(value_.macd);
    if (const auto sig = signal_.value()) {
        value_.signal = *sig;
        value_.histogram = value_.macd - value_.signal;
    }
}

std::optional<Macd::Result> Macd::value() const {
    if (bars_ < slow_period_ || !signal_.value()) {
        return std::nullopt;
    }
    return value_;
}

StochasticOscillator::StochasticOscillator(std::size_t period,
                                           std::size_t k_smooth,
                                           std::size_t d_smooth)
    : period_(period),
      highs_(period),
      lows_(period),
      k_sma_(k_smooth),
      d_sma_(d_smooth) {}

void StochasticOscillator::push(const Bar& bar) {
    highs_.push(bar.high);
    lows_.push(bar.low);
    if (!highs_.full()) {
        return;
    }
    const double hh = max_of(highs_);
    const double ll = min_of(lows_);
    const double raw_k = (hh == ll) ? 50.0
                                    : 100.0 * (bar.close - ll) / (hh - ll);
    k_sma_.push(raw_k);
    if (const auto smoothed_k = k_sma_.value()) {
        d_sma_.push(*smoothed_k);
    }
}

std::optional<StochasticOscillator::Result> StochasticOscillator::value() const {
    const auto k = k_sma_.value();
    const auto d = d_sma_.value();
    if (!k || !d) {
        return std::nullopt;
    }
    return Result{*k, *d};
}

Roc::Roc(std::size_t period) : period_(period), buf_(period + 1) {}

void Roc::push(const Bar& bar) { buf_.push(bar.close); }

std::optional<double> Roc::value() const {
    if (!buf_.full()) {
        return std::nullopt;
    }
    const double old = buf_.front();
    if (old == 0.0) {
        return std::nullopt;
    }
    return 100.0 * (buf_.back() - old) / old;
}

Momentum::Momentum(std::size_t period) : period_(period), buf_(period + 1) {}

void Momentum::push(const Bar& bar) { buf_.push(bar.close); }

std::optional<double> Momentum::value() const {
    if (!buf_.full()) {
        return std::nullopt;
    }
    return buf_.back() - buf_.front();
}

WilliamsR::WilliamsR(std::size_t period)
    : period_(period), highs_(period), lows_(period) {}

void WilliamsR::push(const Bar& bar) {
    highs_.push(bar.high);
    lows_.push(bar.low);
    last_close_ = bar.close;
}

std::optional<double> WilliamsR::value() const {
    if (!highs_.full()) {
        return std::nullopt;
    }
    const double hh = max_of(highs_);
    const double ll = min_of(lows_);
    if (hh == ll) {
        return 0.0;
    }
    return -100.0 * (hh - last_close_) / (hh - ll);
}

Cci::Cci(std::size_t period) : period_(period), tp_(period) {}

void Cci::push(const Bar& bar) {
    tp_.push((bar.high + bar.low + bar.close) / 3.0);
}

std::optional<double> Cci::value() const {
    if (!tp_.full()) {
        return std::nullopt;
    }
    const std::size_t n = tp_.size();
    double sum = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
        sum += tp_[i];
    }
    const double mean = sum / static_cast<double>(n);
    double mean_dev = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
        mean_dev += std::fabs(tp_[i] - mean);
    }
    mean_dev /= static_cast<double>(n);
    if (mean_dev == 0.0) {
        return 0.0;
    }
    return (tp_.back() - mean) / (0.015 * mean_dev);
}

// ---------------------------------------------------------------------------
// Volatility
// ---------------------------------------------------------------------------

void TrueRange::push(const Bar& bar) {
    if (!has_prev_) {
        value_ = bar.high - bar.low;
        has_prev_ = true;
    } else {
        value_ = std::max({bar.high - bar.low,
                           std::fabs(bar.high - prev_close_),
                           std::fabs(bar.low - prev_close_)});
    }
    prev_close_ = bar.close;
}

std::optional<double> TrueRange::value() const {
    return has_prev_ ? std::optional<double>(value_) : std::nullopt;
}

Atr::Atr(std::size_t period) : period_(period) {}

void Atr::push(const Bar& bar) {
    tr_.push(bar);
    const auto tr = tr_.value();
    if (!tr) {
        return;
    }
    if (count_ < period_) {
        value_ += *tr;
        ++count_;
        if (count_ == period_) {
            value_ /= static_cast<double>(period_);
        }
    } else {
        value_ = (value_ * (static_cast<double>(period_) - 1.0) + *tr) /
                 static_cast<double>(period_);
    }
}

std::optional<double> Atr::value() const {
    return count_ >= period_ ? std::optional<double>(value_) : std::nullopt;
}

BollingerBands::BollingerBands(std::size_t period, double k)
    : stats_(period), k_(k) {}

void BollingerBands::push(const Bar& bar) { stats_.push(bar.close); }

std::optional<BollingerBands::Result> BollingerBands::value() const {
    if (!stats_.full()) {
        return std::nullopt;
    }
    const double middle = stats_.mean();
    const double sd = stats_.population_stddev();
    return Result{middle, middle + k_ * sd, middle - k_ * sd};
}

RollingVariance::RollingVariance(std::size_t window) : stats_(window) {}

void RollingVariance::push(const Bar& bar) { stats_.push(bar.close); }

std::optional<double> RollingVariance::value() const {
    return stats_.full() ? std::optional<double>(stats_.population_variance())
                         : std::nullopt;
}

RollingStdDev::RollingStdDev(std::size_t window) : stats_(window) {}

void RollingStdDev::push(const Bar& bar) { stats_.push(bar.close); }

std::optional<double> RollingStdDev::value() const {
    return stats_.full() ? std::optional<double>(stats_.population_stddev())
                         : std::nullopt;
}

HistoricalVolatility::HistoricalVolatility(std::size_t period,
                                           double periods_per_year)
    : period_(period),
      periods_per_year_(periods_per_year),
      logret_stats_(period) {}

void HistoricalVolatility::push(const Bar& bar) {
    if (!has_prev_) {
        prev_close_ = bar.close;
        has_prev_ = true;
        return;
    }
    const double r = std::log(bar.close / prev_close_);
    prev_close_ = bar.close;
    logret_stats_.push(r);
}

std::optional<double> HistoricalVolatility::value() const {
    if (!logret_stats_.full()) {
        return std::nullopt;
    }
    return logret_stats_.sample_stddev() * std::sqrt(periods_per_year_);
}

// ---------------------------------------------------------------------------
// Volume
// ---------------------------------------------------------------------------

void Obv::push(const Bar& bar) {
    if (!has_prev_) {
        has_prev_ = true;
        value_ = 0.0;
    } else if (bar.close > prev_close_) {
        value_ += static_cast<double>(bar.volume);
    } else if (bar.close < prev_close_) {
        value_ -= static_cast<double>(bar.volume);
    }
    prev_close_ = bar.close;
}

std::optional<double> Obv::value() const {
    return has_prev_ ? std::optional<double>(value_) : std::nullopt;
}

void Vwap::push(const Bar& bar) {
    const double tp = (bar.high + bar.low + bar.close) / 3.0;
    const double v = static_cast<double>(bar.volume);
    pv_sum_ += tp * v;
    v_sum_ += v;
}

std::optional<double> Vwap::value() const {
    return v_sum_ > 0.0 ? std::optional<double>(pv_sum_ / v_sum_) : std::nullopt;
}

// ---------------------------------------------------------------------------
// Returns
// ---------------------------------------------------------------------------

void SimpleReturns::push(const Bar& bar) {
    if (!has_prev_) {
        has_prev_ = true;
    } else {
        value_ = (bar.close - prev_close_) / prev_close_;
        ready_ = true;
    }
    prev_close_ = bar.close;
}

std::optional<double> SimpleReturns::value() const {
    return ready_ ? std::optional<double>(value_) : std::nullopt;
}

void LogReturns::push(const Bar& bar) {
    if (!has_prev_) {
        has_prev_ = true;
    } else {
        value_ = std::log(bar.close / prev_close_);
        ready_ = true;
    }
    prev_close_ = bar.close;
}

std::optional<double> LogReturns::value() const {
    return ready_ ? std::optional<double>(value_) : std::nullopt;
}

} // namespace quant
