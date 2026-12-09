# ADR-0003: Prices as double vs. integer price steps

- **Status:** accepted
- **Date:** 2026-12-09

## Context

The course's seminar example stores prices as integers in price steps (e.g.
`285.43 → 28543`) to guarantee bit-exact dataset reproducibility (its ADR-0001).
We must decide how to store prices in `Bar` and in the indicators.

## Options considered

1. **Integer price steps (`int64_t`).** Exact, reproducible, matches the
   seminar example. But every indicator would have to convert back to `double`
   for math (averages, log returns, square roots, standard deviations are
   inherently floating-point), and it complicates the simulated feed and the
   public API.

2. **`double` prices.** Natural for indicator math, simple API. Reproducibility
   must then come from elsewhere (fixed-seed RNG + deterministic order).

## Decision

Store prices as `double` (option 2), and obtain reproducibility from a
**fixed-seed generator** in `SimulatedFeed` and deterministic single-threaded
computation. Document the trade-off in `types.hpp`.

## Consequences

- Indicator code is straightforward and matches how TA libraries actually work.
- Two runs with the same parameters are bit-identical (same seed, same order),
  satisfying the reproducibility requirement even without integer prices.
- If bit-exact persistence of market data (e.g. storing bars and recomputing a
  SHA-256) were a hard requirement, we would revisit option 1.
