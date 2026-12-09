#include "quant/engine.hpp"

namespace quant {

void IndicatorEngine::on_bar(const Bar& bar) {
    sma.push(bar);
    ema.push(bar);
    wma.push(bar);

    rsi.push(bar);
    macd.push(bar);
    stoch.push(bar);
    roc.push(bar);
    momentum.push(bar);
    williams_r.push(bar);
    cci.push(bar);

    true_range.push(bar);
    atr.push(bar);
    bollinger.push(bar);
    rolling_variance.push(bar);
    rolling_stddev.push(bar);
    hist_vol.push(bar);

    obv.push(bar);
    vwap.push(bar);

    simple_returns.push(bar);
    log_returns.push(bar);
}

} // namespace quant
