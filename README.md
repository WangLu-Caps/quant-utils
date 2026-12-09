# quant-utils

A small, self-contained **C++17 technical-indicator library** — a TA-Lib-like
streaming engine for quantitative analysis and algorithmic trading. It is the
project for the course *"Software Engineering and C++ for quantitative
analysis and algorithmic trading"* (project topic: **«Построение торгового
индикатора»**).

The engine consumes a stream of OHLCV bars (from a simulated real-time feed),
updates **20 indicators in a single pass**, and emits one CSV row of indicator
values per bar. There is no GUI; input/output use standard streams.

## What it computes

20 streaming indicators, all computed online (one pass, O(1) per bar):

| Group | Indicators |
|-------|-----------|
| Trend / overlap | SMA, EMA, WMA |
| Momentum | RSI, MACD, Stochastic, ROC, Momentum, Williams %R, CCI |
| Volatility | True Range, ATR, Bollinger Bands, rolling variance, rolling std-dev, historical volatility |
| Volume | OBV, VWAP |
| Returns | simple returns, log returns |

Rolling variance / standard deviation use a one-pass O(1) algorithm; the
canonical **Welford's algorithm** is implemented for running statistics
(`WelfordRunningStats`). See [ADR-0001](docs/adr/ADR-0001-variance-welford-vs-sos.md).

## Project structure

```
quant-utils/
├── include/quant/       # public headers (domain + ports + adapters)
├── src/                 # library implementation (indicators, engine, adapters)
├── apps/                # CLI executable (composition root)
├── tests/               # unit tests (GoogleTest)
├── benchmark/           # benchmarks (Google Benchmark)
├── docs/                # requirements, architecture (C4), ADRs
├── cmake/               # architecture-enforcement CMake script
├── .github/workflows/   # CI/CD (GitHub Actions)
└── Doxyfile             # Doxygen configuration
```

## Architecture (summary)

The design uses **ports and adapters**: the domain (`libquant`) knows only the
`PriceFeed` and `IndicatorSink` interfaces; the concrete `SimulatedFeed` and
`ConsoleSink` adapters are wired together in `apps/main.cpp`. A CMake target
`check-architecture` fails the build if the domain ever includes an adapter
header. See [docs/architecture.md](docs/architecture.md) and the ADRs.

## Requirements

- CMake >= 3.16
- A C++17 compiler (GCC, Clang or MSVC)
- Git (the build downloads GoogleTest and Google Benchmark automatically)

## Build & run

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j

# run the engine over 500 simulated bars (prints CSV to stdout)
./build/quant_cli 500

# or read bars from a CSV file (timestamp,open,high,low,close,volume)
./build/quant_cli --csv path/to/bars.csv
```

## Tests

Tests use [GoogleTest](https://github.com/google/googletest) and run in CI:

```bash
cmake -S . -B build
cmake --build build -j
ctest --test-dir build --output-on-failure
```

## Benchmarks

Benchmarks use [Google Benchmark](https://github.com/google/benchmark) and run
in CI (results are printed to the CI log):

```bash
./build/benchmark/bench_indicators
```

## Documentation

Doxygen documentation is published automatically to GitHub Pages on every push
to `main`:

[Project documentation](https://WangLu-Caps.github.io/quant-utils/)

A rendered indicator chart (close price + SMA + Bollinger Bands) is also
published:

[Indicator visualization](https://WangLu-Caps.github.io/quant-utils/chart.html)

Generate it locally with:

```bash
doxygen Doxyfile   # HTML output in docs/html/
```

Human-readable design documents:

- [Requirements](docs/requirements.md)
- [Architecture (C4 + decisions)](docs/architecture.md)
- [ADR index](docs/adr/)

## CI/CD

On every push and pull request, GitHub Actions:

1. builds the project (this also runs the architecture check),
2. runs the CLI demo,
3. runs the unit tests (`ctest`),
4. runs the benchmark and prints its results to the CI log,

and on every push to `main` it also builds and publishes the Doxygen
documentation to GitHub Pages.
