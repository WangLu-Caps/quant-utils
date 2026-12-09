# ADR-0004: Concrete engine — no virtual dispatch on the hot path

- **Status:** accepted
- **Date:** 2026-12-09

## Context

The engine updates 20 indicators for every bar. A natural OO design would be an
abstract `Indicator` base with a virtual `push()`/`value()`, and the engine
holding a `vector<unique_ptr<Indicator>>`. But the course (lecture 10) points
out that virtual calls and polymorphism are avoided on trading-engine hot
paths because they are unpredictable and slow.

## Options considered

1. **Virtual interface per indicator.** Generic and extensible, but a virtual
   call per indicator per bar, plus heap allocation for each indicator.

2. **Concrete engine with direct member calls.** `IndicatorEngine` holds each
   of the 20 indicators as a concrete member and calls them directly. No
   virtual dispatch, no per-indicator allocation, everything is inline-able.

3. **Template-based composition (CRTP).** Compile-time polymorphism, but
   significantly more complex and harder to read.

## Decision

Use a **concrete engine with direct calls** (option 2). `IndicatorEngine` is a
plain class with 20 concrete indicator members; `on_bar()` calls each one
directly. The only virtual calls are the two ports (`PriceFeed::next()`,
`IndicatorSink::write()`), each executed once per bar, not per indicator.

## Consequences

- Predictable, low, allocation-free per-bar cost — matches the "low-latency
  thinking" and "avoid complex code" requirements.
- Adding a 21st indicator means editing `IndicatorEngine` (adding a member and
  one call); this is an acceptable, explicit change and keeps the hot path
  transparent.
- The design favors simplicity and performance over run-time extensibility,
  which is the right trade-off for a library of a fixed indicator set.
