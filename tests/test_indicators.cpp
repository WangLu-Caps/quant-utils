#include "quant/csv_feed.hpp"
#include "quant/engine.hpp"
#include "quant/indicators.hpp"
#include "quant/welford.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <cstdio>
#include <fstream>
#include <optional>

namespace {

using quant::Bar;

Bar close_only(double c) {
    Bar b;
    b.open = b.high = b.low = b.close = c;
    b.volume = 0;
    return b;
}

Bar ohlcv(double o, double h, double l, double c, std::int64_t v = 0) {
    Bar b;
    b.open = o;
    b.high = h;
    b.low = l;
    b.close = c;
    b.volume = v;
    return b;
}

} // namespace

// ---------------------------------------------------------------------------
// Statistics
// ---------------------------------------------------------------------------

TEST(WelfordRunningStats, KnownSequence) {
    quant::WelfordRunningStats w;
    for (double x : {1.0, 2.0, 3.0, 4.0, 5.0}) {
        w.push(x);
    }
    EXPECT_EQ(w.count(), 5u);
    EXPECT_DOUBLE_EQ(w.mean(), 3.0);
    EXPECT_DOUBLE_EQ(w.population_variance(), 2.0);
    EXPECT_DOUBLE_EQ(w.sample_variance(), 2.5);
    EXPECT_DOUBLE_EQ(w.population_stddev(), std::sqrt(2.0));
}

TEST(RollingStats, SlidingWindow) {
    quant::RollingStats r(3);
    for (double x : {1.0, 2.0, 3.0}) {
        r.push(x);
    }
    EXPECT_DOUBLE_EQ(r.mean(), 2.0);
    EXPECT_NEAR(r.population_variance(), 2.0 / 3.0, 1e-12);

    r.push(4.0); // window becomes {2,3,4}
    EXPECT_DOUBLE_EQ(r.mean(), 3.0);
    EXPECT_NEAR(r.population_variance(), 2.0 / 3.0, 1e-12);
}

// ---------------------------------------------------------------------------
// Trend / overlap
// ---------------------------------------------------------------------------

TEST(Sma, WindowOfThree) {
    quant::Sma sma(3);
    std::vector<double> got;
    for (double x : {1.0, 2.0, 3.0, 4.0, 5.0}) {
        sma.push(close_only(x));
        auto v = sma.value();
        got.push_back(v ? *v : std::nan(""));
    }
    ASSERT_EQ(got.size(), 5u);
    EXPECT_TRUE(std::isnan(got[0]));
    EXPECT_TRUE(std::isnan(got[1]));
    EXPECT_DOUBLE_EQ(got[2], 2.0);
    EXPECT_DOUBLE_EQ(got[3], 3.0);
    EXPECT_DOUBLE_EQ(got[4], 4.0);
}

TEST(Ema, PeriodThree) {
    quant::Ema ema(3); // alpha = 2/(3+1) = 0.5
    ema.push(close_only(1.0));
    EXPECT_DOUBLE_EQ(*ema.value(), 1.0);
    ema.push(close_only(2.0));
    EXPECT_DOUBLE_EQ(*ema.value(), 1.5);
    ema.push(close_only(3.0));
    EXPECT_DOUBLE_EQ(*ema.value(), 2.25);
}

TEST(Wma, WindowOfThree) {
    quant::Wma wma(3);
    for (double x : {1.0, 2.0, 3.0, 4.0}) {
        wma.push(close_only(x));
    }
    // last three = {2,3,4}, weights 1,2,3 -> (2+6+12)/6
    EXPECT_DOUBLE_EQ(*wma.value(), 20.0 / 6.0);
}

// ---------------------------------------------------------------------------
// Momentum
// ---------------------------------------------------------------------------

TEST(Rsi, AllGains) {
    quant::Rsi rsi(3);
    for (double x : {1.0, 2.0, 3.0, 4.0}) {
        rsi.push(close_only(x));
    }
    ASSERT_TRUE(rsi.value());
    EXPECT_DOUBLE_EQ(*rsi.value(), 100.0);
}

TEST(Macd, ProducesValueAfterSlowPeriod) {
    quant::Macd macd;
    for (int i = 0; i < 30; ++i) {
        macd.push(close_only(100.0 + i));
    }
    ASSERT_TRUE(macd.value());
    EXPECT_TRUE(std::isfinite(macd.value()->macd));
    EXPECT_TRUE(std::isfinite(macd.value()->signal));
}

TEST(StochasticOscillator, KnownValue) {
    // A flat range: HH = LL -> raw %K = 50 (our degenerate-case convention).
    quant::StochasticOscillator stoch(3, 2, 2);
    for (int i = 0; i < 10; ++i) {
        stoch.push(ohlcv(10, 10, 10, 10));
    }
    ASSERT_TRUE(stoch.value());
    EXPECT_DOUBLE_EQ(stoch.value()->k, 50.0);
    EXPECT_DOUBLE_EQ(stoch.value()->d, 50.0);
}

TEST(Roc, PeriodTwo) {
    quant::Roc roc(2);
    for (double x : {1.0, 2.0, 3.0}) {
        roc.push(close_only(x));
    }
    ASSERT_TRUE(roc.value());
    EXPECT_DOUBLE_EQ(*roc.value(), 100.0 * (3.0 - 1.0) / 1.0);
}

TEST(Momentum, PeriodTwo) {
    quant::Momentum mom(2);
    for (double x : {1.0, 2.0, 3.0}) {
        mom.push(close_only(x));
    }
    ASSERT_TRUE(mom.value());
    EXPECT_DOUBLE_EQ(*mom.value(), 3.0 - 1.0);
}

TEST(WilliamsR, KnownValue) {
    quant::WilliamsR wr(2);
    wr.push(ohlcv(6, 10, 5, 6));
    wr.push(ohlcv(9, 10, 5, 9));
    ASSERT_TRUE(wr.value());
    // HH=10, LL=5, close=9 -> -100*(10-9)/(10-5) = -20
    EXPECT_DOUBLE_EQ(*wr.value(), -20.0);
}

TEST(Cci, ProducesFiniteValue) {
    quant::Cci cci(5);
    for (int i = 0; i < 40; ++i) {
        cci.push(ohlcv(10, 12, 9, 10.0 + i * 0.05, 100));
    }
    ASSERT_TRUE(cci.value());
    EXPECT_TRUE(std::isfinite(*cci.value()));
}

// ---------------------------------------------------------------------------
// Volatility
// ---------------------------------------------------------------------------

TEST(TrueRange, KnownValues) {
    quant::TrueRange tr;
    tr.push(ohlcv(9, 10, 8, 9));
    EXPECT_DOUBLE_EQ(*tr.value(), 2.0); // high - low (no previous close yet)
    tr.push(ohlcv(11, 12, 9, 11));
    // max(12-9, |12-9|, |9-9|) = 3
    EXPECT_DOUBLE_EQ(*tr.value(), 3.0);
}

TEST(Atr, ProducesFiniteValue) {
    quant::Atr atr(3);
    for (int i = 0; i < 10; ++i) {
        atr.push(ohlcv(10, 12, 9, 11, 100));
    }
    ASSERT_TRUE(atr.value());
    EXPECT_TRUE(std::isfinite(*atr.value()));
}

TEST(BollingerBands, KnownValues) {
    quant::BollingerBands bb(3, 2.0);
    for (double x : {1.0, 2.0, 3.0}) {
        bb.push(close_only(x));
    }
    ASSERT_TRUE(bb.value());
    const double sd = std::sqrt(2.0 / 3.0);
    EXPECT_NEAR(bb.value()->middle, 2.0, 1e-12);
    EXPECT_NEAR(bb.value()->upper, 2.0 + 2.0 * sd, 1e-12);
    EXPECT_NEAR(bb.value()->lower, 2.0 - 2.0 * sd, 1e-12);
}

TEST(RollingVarianceAndStdDev, KnownValues) {
    quant::RollingVariance rv(3);
    quant::RollingStdDev rs(3);
    for (double x : {1.0, 2.0, 3.0}) {
        rv.push(close_only(x));
        rs.push(close_only(x));
    }
    ASSERT_TRUE(rv.value());
    ASSERT_TRUE(rs.value());
    EXPECT_NEAR(*rv.value(), 2.0 / 3.0, 1e-12);
    EXPECT_NEAR(*rs.value(), std::sqrt(2.0 / 3.0), 1e-12);
}

TEST(HistoricalVolatility, ProducesFiniteValue) {
    quant::HistoricalVolatility hv(5, 252.0);
    for (int i = 0; i < 20; ++i) {
        hv.push(close_only(100.0 + i * 0.5));
    }
    ASSERT_TRUE(hv.value());
    EXPECT_TRUE(std::isfinite(*hv.value()));
}

// ---------------------------------------------------------------------------
// Volume
// ---------------------------------------------------------------------------

TEST(Obv, Cumulative) {
    quant::Obv obv;
    obv.push(ohlcv(10, 10, 10, 10, 100));
    EXPECT_DOUBLE_EQ(*obv.value(), 0.0);
    obv.push(ohlcv(11, 11, 11, 11, 200)); // up -> +200
    EXPECT_DOUBLE_EQ(*obv.value(), 200.0);
    obv.push(ohlcv(10, 10, 10, 10, 300)); // down -> -300
    EXPECT_DOUBLE_EQ(*obv.value(), -100.0);
}

TEST(Vwap, KnownValue) {
    quant::Vwap vwap;
    vwap.push(ohlcv(10, 10, 10, 10, 100)); // tp=10, pv=1000
    vwap.push(ohlcv(20, 20, 20, 20, 100)); // tp=20, pv=2000
    ASSERT_TRUE(vwap.value());
    EXPECT_DOUBLE_EQ(*vwap.value(), 15.0);
}

// ---------------------------------------------------------------------------
// Returns
// ---------------------------------------------------------------------------

TEST(SimpleReturns, KnownValues) {
    quant::SimpleReturns sr;
    sr.push(close_only(100.0));
    EXPECT_FALSE(sr.value()); // not ready on the first bar
    sr.push(close_only(110.0));
    ASSERT_TRUE(sr.value());
    EXPECT_DOUBLE_EQ(*sr.value(), 0.1);
}

TEST(LogReturns, KnownValue) {
    quant::LogReturns lr;
    lr.push(close_only(100.0));
    lr.push(close_only(110.0));
    ASSERT_TRUE(lr.value());
    EXPECT_DOUBLE_EQ(*lr.value(), std::log(1.1));
}

// ---------------------------------------------------------------------------
// Engine smoke test
// ---------------------------------------------------------------------------

TEST(IndicatorEngine, AllIndicatorsWarmUp) {
    quant::IndicatorEngine engine;
    for (int i = 0; i < 60; ++i) {
        engine.on_bar(ohlcv(100.0, 102.0, 98.0, 100.0 + i * 0.1, 1000));
    }
    // After 60 bars every indicator must be ready.
    EXPECT_TRUE(engine.sma.value());
    EXPECT_TRUE(engine.ema.value());
    EXPECT_TRUE(engine.wma.value());
    EXPECT_TRUE(engine.rsi.value());
    EXPECT_TRUE(engine.macd.value());
    EXPECT_TRUE(engine.stoch.value());
    EXPECT_TRUE(engine.roc.value());
    EXPECT_TRUE(engine.momentum.value());
    EXPECT_TRUE(engine.williams_r.value());
    EXPECT_TRUE(engine.cci.value());
    EXPECT_TRUE(engine.true_range.value());
    EXPECT_TRUE(engine.atr.value());
    EXPECT_TRUE(engine.bollinger.value());
    EXPECT_TRUE(engine.rolling_variance.value());
    EXPECT_TRUE(engine.rolling_stddev.value());
    EXPECT_TRUE(engine.hist_vol.value());
    EXPECT_TRUE(engine.obv.value());
    EXPECT_TRUE(engine.vwap.value());
    EXPECT_TRUE(engine.simple_returns.value());
    EXPECT_TRUE(engine.log_returns.value());
}

TEST(CsvFeed, ReadsBars) {
    const char* path = "csv_feed_test.csv";
    {
        std::ofstream f(path);
        f << "timestamp,open,high,low,close,volume\n";
        f << "0,1.0,2.0,0.5,1.5,100\n";
        f << "60000,1.5,2.5,1.0,2.0,200\n";
    }

    quant::CsvFeed feed(path);
    const auto b1 = feed.next();
    ASSERT_TRUE(b1);
    EXPECT_EQ(b1->timestamp, 0);
    EXPECT_DOUBLE_EQ(b1->open, 1.0);
    EXPECT_DOUBLE_EQ(b1->close, 1.5);
    EXPECT_EQ(b1->volume, 100);

    const auto b2 = feed.next();
    ASSERT_TRUE(b2);
    EXPECT_DOUBLE_EQ(b2->close, 2.0);
    EXPECT_EQ(b2->volume, 200);

    EXPECT_FALSE(feed.next());  // end of file
    std::remove(path);
}
