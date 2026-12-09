#pragma once

#include "quant/indicators.hpp"
#include "quant/types.hpp"

namespace quant {

/// \brief The real-time indicator engine.
///
/// Holds all 20 indicators and updates them for every incoming \ref Bar in a
/// single pass. It is deliberately a concrete class with direct member calls
/// (no virtual dispatch in the per-bar hot path) — this matches the
/// "low-latency thinking" requirement; the trade-off is documented in
/// docs/adr/ADR-0002.
class IndicatorEngine {
public:
    void on_bar(const Bar& bar);

    // Trend / overlap
    Sma sma{20};
    Ema ema{20};
    Wma wma{20};

    // Momentum
    Rsi rsi{14};
    Macd macd;
    StochasticOscillator stoch;
    Roc roc{10};
    Momentum momentum{10};
    WilliamsR williams_r{14};
    Cci cci{20};

    // Volatility
    TrueRange true_range;
    Atr atr{14};
    BollingerBands bollinger{20, 2.0};
    RollingVariance rolling_variance{20};
    RollingStdDev rolling_stddev{20};
    HistoricalVolatility hist_vol{20, 252.0};

    // Volume
    Obv obv;
    Vwap vwap;

    // Returns
    SimpleReturns simple_returns;
    LogReturns log_returns;
};

} // namespace quant
