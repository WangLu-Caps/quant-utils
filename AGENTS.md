# AGENTS.md

Guidance for AI coding agents (Claude Code, Cursor, Copilot, etc.) working on
this repository.

## Project purpose

`quant-utils` is a small C++17 technical-indicator library (a TA-Lib-like
streaming engine): it ingests a stream of OHLCV bars and computes 20 indicators
in a single pass. It is the project for the course *"Software Engineering and
C++ for quantitative analysis and algorithmic trading"* (topic: «Построение
торгового индикатора»). The goal is a clean, well-engineered, fully automated
project rather than a large feature set.

## Project structure

- `include/quant/` — public headers: domain (`indicators`, `engine`, `welford`,
  `types`, `ring_buffer`), ports (`feed`, `sink`), adapters (`simulated_feed`,
  `csv_feed`, `console_sink`).
- `src/` — implementation: `indicators.cpp`, `engine.cpp`, `simulated_feed.cpp`,
  `csv_feed.cpp`, `console_sink.cpp`.
- `apps/main.cpp` — composition root (the only place concrete adapters are named).
- `tests/` — unit tests (GoogleTest).
- `benchmark/` — benchmarks (Google Benchmark).
- `docs/` — requirements, architecture (C4), ADRs. Keep in sync with the code.
- `cmake/` — architecture-enforcement script.
- `.github/workflows/` — CI/CD (GitHub Actions).

## Commands

```bash
# Configure + build
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j

# Run the CLI demo (N bars)
./build/quant_cli 500

# Run unit tests
ctest --test-dir build --output-on-failure

# Run benchmarks
./build/benchmark/bench_indicators

# Generate documentation
doxygen Doxyfile
```

## Code style

- C++17, no compiler extensions; `-Wall -Wextra` clean.
- Everything lives in the `quant::` namespace.
- `#pragma once` header guards.
- Public headers carry Doxygen `///` comments.
- Indicators follow one contract: `push(const Bar&)` + `value()` returning
  `std::optional` (nullopt = "not ready yet").

## Architecture rule (enforced)

The domain (`src/indicators.cpp`, `src/engine.cpp`) must **never** include an
adapter header (`simulated_feed.hpp`, `console_sink.hpp`) — only the ports.
This is checked by `check-architecture` on every build.

## Rules and constraints for agents

- Before finishing any task: configure, build, run the tests and the
  architecture check. All must pass.
- Do not modify `.github/workflows/` or CI/CD configuration unless explicitly
  asked.
- Do not change the public API in `include/quant/` without updating the
  corresponding tests, benchmarks, docs and ADRs.
- Do not add third-party dependencies beyond GoogleTest and Google Benchmark
  without an explicit request.
- Do not commit build artifacts (`build/`, `docs/html/`).
- Keep `docs/` (requirements, architecture, ADRs) in sync with code changes.
