#include "quant/engine.hpp"
#include "quant/indicators.hpp"
#include "quant/welford.hpp"

#include <benchmark/benchmark.h>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace {

quant::Bar make_bar(double price, std::int64_t volume) {
    quant::Bar b;
    b.timestamp = 0;
    b.open = price;
    b.high = price * 1.01;
    b.low = price * 0.99;
    b.close = price;
    b.volume = volume;
    return b;
}

std::vector<quant::Bar> make_bars(std::size_t n) {
    std::vector<quant::Bar> bars;
    bars.reserve(n);
    double price = 100.0;
    for (std::size_t i = 0; i < n; ++i) {
        price *= 1.0 + 0.001 * ((i % 2 == 0) ? 1.0 : -1.0);
        bars.push_back(make_bar(price, 1000));
    }
    return bars;
}

// The whole engine: 20 indicators updated in one pass per bar.
static void BM_Engine(benchmark::State& state) {
    const auto bars = make_bars(static_cast<std::size_t>(state.range(0)));
    for (auto _ : state) {
        quant::IndicatorEngine engine;
        for (const auto& b : bars) {
            engine.on_bar(b);
        }
        benchmark::DoNotOptimize(engine.sma.value());
    }
    state.SetItemsProcessed(static_cast<std::int64_t>(state.iterations()) *
                            static_cast<std::int64_t>(bars.size()));
    state.SetComplexityN(state.range(0));
}
BENCHMARK(BM_Engine)->Range(1 << 10, 1 << 18)->Complexity();

static void BM_Sma(benchmark::State& state) {
    const auto bars = make_bars(static_cast<std::size_t>(state.range(0)));
    for (auto _ : state) {
        quant::Sma sma(20);
        for (const auto& b : bars) {
            sma.push(b);
        }
        benchmark::DoNotOptimize(sma.value());
    }
    state.SetItemsProcessed(static_cast<std::int64_t>(state.iterations()) *
                            static_cast<std::int64_t>(bars.size()));
    state.SetComplexityN(state.range(0));
}
BENCHMARK(BM_Sma)->Range(1 << 10, 1 << 18)->Complexity();

static void BM_RollingVariance(benchmark::State& state) {
    const auto bars = make_bars(static_cast<std::size_t>(state.range(0)));
    for (auto _ : state) {
        quant::RollingVariance rv(20);
        for (const auto& b : bars) {
            rv.push(b);
        }
        benchmark::DoNotOptimize(rv.value());
    }
    state.SetItemsProcessed(static_cast<std::int64_t>(state.iterations()) *
                            static_cast<std::int64_t>(bars.size()));
    state.SetComplexityN(state.range(0));
}
BENCHMARK(BM_RollingVariance)->Range(1 << 10, 1 << 18)->Complexity();

static void BM_WelfordRunning(benchmark::State& state) {
    const auto bars = make_bars(static_cast<std::size_t>(state.range(0)));
    for (auto _ : state) {
        quant::WelfordRunningStats w;
        for (const auto& b : bars) {
            w.push(b.close);
        }
        benchmark::DoNotOptimize(w.population_variance());
    }
    state.SetItemsProcessed(static_cast<std::int64_t>(state.iterations()) *
                            static_cast<std::int64_t>(bars.size()));
    state.SetComplexityN(state.range(0));
}
BENCHMARK(BM_WelfordRunning)->Range(1 << 10, 1 << 18)->Complexity();

} // namespace

BENCHMARK_MAIN();
