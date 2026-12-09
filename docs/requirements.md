# Requirements — quant-utils (indicator engine)

Project: **«Построение торгового индикатора»** — a TA-Lib-like library of
streaming technical indicators for quantitative analysis and algorithmic
trading.

The engine consumes a stream of OHLCV bars (from a simulated real-time feed),
updates ~20 indicators in a single pass, and emits one row of indicator values
per bar. There is no GUI; input/output use standard streams.

## 1. Functional requirements

| ID    | Requirement | Acceptance criteria |
|-------|-------------|---------------------|
| FR-1  | Ingest a stream of OHLCV bars through a `PriceFeed` port (from a simulated feed or a CSV file). | `IndicatorEngine::on_bar()` updates all indicators from one `Bar`. |
| FR-2  | Compute 20 technical indicators: SMA, EMA, WMA, RSI, MACD, Stochastic, ROC, Momentum, Williams %R, CCI, True Range, ATR, Bollinger Bands, rolling variance, rolling standard deviation, historical volatility, OBV, VWAP, simple returns, log returns. | Every indicator has a unit test with known values (see `tests/test_indicators.cpp`). |
| FR-3  | Compute rolling variance / standard deviation in one pass (Welford-style). | `RollingStats` updates in O(1) per value; test asserts known variance. |
| FR-4  | Emit one row of indicator values per bar through an `IndicatorSink` port. | The CLI prints a CSV header followed by one row per bar. |
| FR-5  | Reproducible data generation. | The simulated feed uses a fixed seed; two runs with the same parameters produce identical output. |
| FR-6  | Make "not ready" explicit. | Indicators return `std::nullopt` until enough bars have been fed (no magic NaN). |
| FR-7  | Read bars from a CSV file (`timestamp,open,high,low,close,volume`). | `CsvFeed` parses the file; test `CsvFeed.ReadsBars`; CLI flag `--csv`. |

## 2. Non-functional (technical) requirements

| ID    | Requirement | Acceptance criteria |
|-------|-------------|---------------------|
| NFR-1 | **Performance**: the engine processes a bar (all 20 indicators) with predictable, low latency. | Measured by Google Benchmark in CI: `BM_Engine` reports throughput; target ≤ 20 µs/bar (p50) on the CI runner. |
| NFR-2 | **Portability**: builds with CMake and runs on a clean environment (Linux) using only standard I/O. | GitHub Actions build + tests are green on `ubuntu-latest`. |
| NFR-3 | **Maintainability / architecture hygiene**: the domain does not depend on adapters. | `cmake/check_no_adapter_dep.cmake` fails the build if a domain source includes an adapter header (ADR-0002). |
| NFR-4 | **Quality**: self-documenting code, no duplication, standard C++17. | `-Wall -Wextra` clean; Doxygen comments on public API; CI unit tests pass. |
| NFR-5 | **No runtime allocation on the hot path**: rolling windows are preallocated. | `RingBuffer`/`RollingStats` allocate only in their constructor (documented in code + ADR-0004). |
| NFR-6 | **No GUI**, standard I/O only (project constraint from lecture 1). | The CLI is a console application. |

## 3. Traceability

| Requirement | Where implemented / verified |
|-------------|------------------------------|
| FR-1 | `include/quant/feed.hpp`, `src/engine.cpp` |
| FR-7 | `include/quant/csv_feed.hpp`, `src/csv_feed.cpp`, test `CsvFeed.ReadsBars` |
| FR-2, FR-6 | `include/quant/indicators.hpp`, `src/indicators.cpp`, `tests/test_indicators.cpp` |
| FR-3 | `include/quant/welford.hpp`, tests `WelfordRunningStats` / `RollingStats` |
| FR-4 | `include/quant/sink.hpp`, `apps/main.cpp` |
| FR-5 | `src/simulated_feed.cpp` (fixed seed), test/benchmark reproducibility |
| NFR-1 | `benchmark/bench_indicators.cpp` (runs in CI, results in the log) |
| NFR-2 | `.github/workflows/ci.yml` |
| NFR-3 | `cmake/check_no_adapter_dep.cmake` + `CMakeLists.txt` (`check-architecture`) |
| NFR-4, NFR-5 | code review + `-Wall -Wextra`, `RingBuffer` design |

## 4. Out of scope (Non-Goals)

- Connecting to a real exchange (MOEX ISS / FIX) — the feed is simulated.
- GUI / web dashboard.
- Order routing, execution, or portfolio/risk management.
- Implementing all requirements is not required (per lecture 1): the project
  focuses on a small, high-quality, well-engineered core rather than a large
  feature set.
