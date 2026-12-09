# ADR-0002: Ports and adapters — the domain must not depend on adapters

- **Status:** accepted
- **Date:** 2026-12-09

## Context

The engine needs two external concerns: where bars come from (data source) and
where computed values go (output). If the indicator math directly referenced a
concrete source (e.g. a network feed) or a concrete sink (e.g. stdout), the
domain would be impossible to test in isolation and hard to extend.

The course's running example ("Два источника" research platform) uses exactly
this pattern: a `IBarSource` port implemented by several adapters.

## Options considered

1. **Direct coupling.** `IndicatorEngine` creates and uses `SimulatedFeed` and
   `ConsoleSink` directly. Simplest, but the domain becomes untestable and
   tied to one data source/output.

2. **Ports and adapters (hexagonal).** The domain depends only on two abstract
   interfaces (`PriceFeed`, `IndicatorSink`); concrete adapters implement them;
   a composition root wires them. Testable, replaceable, matches industry
   practice and the course material.

3. **Template-based feeds.** Make `IndicatorEngine` a template over the feed
   type. Zero virtual overhead, but pushes complexity into headers and makes
   the dependency rule harder to state/check.

## Decision

Use **ports and adapters** (option 2). The domain library (`libquant`) contains
only the indicators, the engine, and the two port interfaces. The adapters
(`SimulatedFeed`, `ConsoleSink`) and the composition root live in the
executable.

To keep the architecture description honest, the rule is enforced at build
time: `cmake/check_no_adapter_dep.cmake` fails the build if a domain source
includes an adapter header.

## Consequences

- The engine is unit-testable with in-memory feeds and sinks (no I/O).
- Adding a real data source (CSV reader, MOEX ISS) means adding a new adapter
  without touching the domain.
- The composition root is the single place where concrete adapters are named.
- The virtual call of the ports happens once per bar (not per indicator), so
  the per-bar overhead is negligible; this is why we still use plain
  interfaces rather than templates (option 3).
