# ADR-0001: One-pass variance — Welford vs. sum-of-squares

- **Status:** accepted
- **Date:** 2026-12-09

## Context

The project must compute rolling (sliding-window) variance and standard
deviation in one pass over a streaming bar feed — the course explicitly
mentions "Welford's algorithm for rolling variance in one pass". These values
back Bollinger Bands and historical volatility.

We need an O(1)-per-bar update with no rescans and no per-bar allocation.

## Options considered

1. **Welford's algorithm (Knuth's running variance).** The classic one-pass,
   numerically stable algorithm for the *cumulative* mean/variance over the
   whole stream. It cannot cheaply "remove" an old value, so it does not
   directly implement a *sliding* window.

2. **Sliding sum / sum-of-squares with a ring buffer.** Keep `Σx` and `Σx²`
   over the last `n` values; on each push add the new value and subtract the
   one leaving the window; `σ² = Σx²/n − mean²`. O(1) per bar, allocation-free,
   and gives exactly the fixed-window semantics we need. Downside: the
   `E[x²]−E[x]²` form can lose precision when values are large relative to
   their spread (catastrophic cancellation).

3. **Sliding Welford (windowed removal).** Numerically stable but noticeably
   more complex; higher risk of subtle bugs for a student project.

## Decision

Provide **both**:

- `WelfordRunningStats` — the canonical Welford algorithm for running
  (cumulative) statistics.
- `RollingStats` — the sliding sum-of-squares for fixed-window variance,
  with the tiny negative results from cancellation clamped to zero.

Technical indicators use `RollingStats` (correct window semantics); the Welford
class is kept, tested, and used as the reference one-pass implementation.

## Consequences

- One-pass, O(1) per bar, no allocation on the hot path — satisfies the
  low-latency requirement.
- The numeric trade-off of the sum-of-squares form is accepted and documented;
  for the price magnitudes (~1e2) and window sizes (≤200) used by technical
  indicators the error is negligible. If the library were reused for, say,
  prices around 1e9 with small windows, we would switch to option 3.
- Two variance implementations exist; the distinction is explained in the
  header docs so readers do not confuse them.
