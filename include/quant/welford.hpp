#pragma once

#include <cmath>
#include <cstddef>
#include <limits>

#include "quant/ring_buffer.hpp"

namespace quant {

/// \brief Welford's online algorithm for running (cumulative) mean and variance.
///
/// This is the classic one-pass, numerically stable algorithm (Knuth, TAOCP
/// vol. 2). It processes each value once and keeps a running mean and the sum
/// of squared deviations \f$M_2\f$, from which the variance is recovered in
/// O(1). Unlike the naive \f$E[x^2]-E[x]^2\f$ formula, it does not suffer from
/// catastrophic cancellation for a long stream.
///
/// It computes *cumulative* statistics over the whole stream since the object
/// was created. For a fixed sliding window, use \ref RollingStats.
class WelfordRunningStats {
public:
    void push(double x) {
        ++count_;
        const double delta = x - mean_;
        mean_ += delta / static_cast<double>(count_);
        const double delta2 = x - mean_;
        m2_ += delta * delta2;
    }

    std::size_t count() const { return count_; }
    double mean() const { return mean_; }

    /// \brief Population variance \f$\sigma^2 = M_2 / n\f$.
    double population_variance() const {
        return count_ ? m2_ / static_cast<double>(count_) : 0.0;
    }

    /// \brief Unbiased (sample) variance \f$s^2 = M_2 / (n-1)\f$.
    double sample_variance() const {
        return count_ > 1 ? m2_ / static_cast<double>(count_ - 1) : 0.0;
    }

    double population_stddev() const { return std::sqrt(population_variance()); }
    double sample_stddev() const { return std::sqrt(sample_variance()); }

private:
    std::size_t count_ = 0;
    double mean_ = 0.0;
    double m2_ = 0.0;  ///< Sum of squared differences from the mean.
};

/// \brief One-pass statistics over a fixed sliding window.
///
/// Maintains a running sum and sum of squares over the last \p window values.
/// Updating is O(1) per value (no rescan of the window) and allocation-free.
/// This is the "rolling variance / rolling standard deviation" building block
/// used by Bollinger Bands, historical volatility, CCI, etc.
///
/// Numerical note: it uses the two-pass-in-one formula
/// \f$\sigma^2 = E[x^2] - E[x]^2\f$, which is fine for the bounded price
/// magnitudes and small windows (20-200) typical of technical indicators;
/// negative values caused by cancellation are clamped to zero. The trade-off
/// is documented in docs/adr/ADR-0001 (Welford vs. sum-of-squares).
class RollingStats {
public:
    explicit RollingStats(std::size_t window) : buf_(window) {}

    void push(double x) {
        if (buf_.capacity() == 0) {
            return;
        }
        if (buf_.full()) {
            const double old = buf_.front();
            sum_ -= old;
            sum_sq_ -= old * old;
        }
        buf_.push(x);
        sum_ += x;
        sum_sq_ += x * x;
    }

    std::size_t size() const { return buf_.size(); }
    std::size_t window() const { return buf_.capacity(); }
    bool full() const { return buf_.full(); }

    double mean() const {
        return buf_.empty() ? nan()
                            : sum_ / static_cast<double>(buf_.size());
    }

    double population_variance() const {
        if (buf_.empty()) {
            return nan();
        }
        const double m = mean();
        const double v = sum_sq_ / static_cast<double>(buf_.size()) - m * m;
        return v > 0.0 ? v : 0.0;
    }

    double sample_variance() const {
        if (buf_.size() < 2) {
            return nan();
        }
        const double n = static_cast<double>(buf_.size());
        return population_variance() * n / (n - 1.0);
    }

    double population_stddev() const { return std::sqrt(population_variance()); }
    double sample_stddev() const { return std::sqrt(sample_variance()); }

private:
    static double nan() { return std::numeric_limits<double>::quiet_NaN(); }

    RingBuffer<double> buf_;
    double sum_ = 0.0;
    double sum_sq_ = 0.0;
};

} // namespace quant
