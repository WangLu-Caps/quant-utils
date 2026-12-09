# Architecture — quant-utils (indicator engine)

This document describes the software architecture of the indicator engine at
three C4 levels. The key architectural decision — **ports and adapters, with
the domain never depending on concrete adapters** — is recorded in
[ADR-0002](adr/ADR-0002-ports-and-adapters.md) and enforced at build time by a
CMake check.

## L1 — System context

```mermaid
flowchart LR
    Analyst["Analyst / researcher"]:::person
    Engine["Indicator engine<br/>(quant-utils)"]:::system
    Market["Simulated market data<br/>(GBM generator)"]:::ext

    Analyst -->|"runs the CLI"| Engine
    Market -->|"stream of OHLCV bars"| Engine
    Engine -->|"CSV indicator values"| Analyst

    classDef person fill:#08427b,color:#fff,stroke:#333
    classDef system fill:#1168bd,color:#fff,stroke:#333
    classDef ext fill:#999999,color:#fff,stroke:#333
```

The system is a single library + CLI used by a quant analyst. Its only external
dependency is a (simulated) market data source; there are no other systems.

## L2 — Containers

```mermaid
flowchart LR
    subgraph System["Indicator engine (quant-utils)"]
        CLI["quant_cli<br/>C++17 console application"]:::container
        Lib["libquant<br/>C++17 static library"]:::container
    end
    Market["Simulated market data"]:::ext
    Analyst["Analyst"]:::person

    Analyst -->|"runs"| CLI
    Market -->|"in-process bar stream"| CLI
    CLI -->|"links"| Lib
    CLI -->|"stdout CSV"| Analyst

    classDef person fill:#08427b,color:#fff,stroke:#333
    classDef container fill:#1168bd,color:#fff,stroke:#333
    classDef ext fill:#999999,color:#fff,stroke:#333
```

Two separately deployable/buildable parts:

- **`libquant`** — the domain: indicator math, rolling statistics, the engine,
  and the two ports (`PriceFeed`, `IndicatorSink`). No adapters.
- **`quant_cli`** — the executable: the adapters (`SimulatedFeed`, `CsvFeed`,
  `ConsoleSink`) and the composition root (`main.cpp`).

## L3 — Components (of `quant_cli`)

```mermaid
flowchart LR
    subgraph quant_cli
        Main["main.cpp<br/>composition root"]:::root
        SimFeed["SimulatedFeed"]:::adapter
        CsvF["CsvFeed"]:::adapter
        ConSink["ConsoleSink"]:::adapter
    end
    subgraph libquant
        Engine["IndicatorEngine<br/>20 indicators"]:::domain
        Feed["PriceFeed (port)"]:::port
        Sink["IndicatorSink (port)"]:::port
    end

    Main -->|"owns"| SimFeed
    Main -->|"owns"| CsvF
    Main -->|"owns"| ConSink
    Main -->|"feeds bars"| Engine
    SimFeed -.->|"implements"| Feed
    CsvF -.->|"implements"| Feed
    ConSink -.->|"implements"| Sink
    Engine -->|"depends on (abstract)"| Feed
    Engine -->|"depends on (abstract)"| Sink

    classDef root fill:#6c8ebf,color:#fff,stroke:#333
    classDef adapter fill:#82b366,color:#fff,stroke:#333
    classDef domain fill:#d6b656,color:#111,stroke:#333
    classDef port fill:#9673a6,color:#fff,stroke:#333
```

The dependency rule: solid arrows are runtime calls; dotted arrows are
"implements". The domain (`IndicatorEngine`) knows only the two **ports**
(interfaces); it never names `SimulatedFeed`, `CsvFeed` or `ConsoleSink`. Only
`main.cpp` — the composition root — knows the concrete adapters
(ADR-0002). A CMake target `check-architecture` verifies this at build time.

## The "story" of one bar

For every bar the composition root pulls from the feed, the engine updates all
20 indicators in a single pass and the sink writes one CSV row:

```
SimulatedFeed → IndicatorEngine.on_bar(Bar) → [20 indicators] → ConsoleSink.write(row)
```

The design deliberately avoids virtual dispatch inside the per-bar loop:
`IndicatorEngine` is a concrete class that calls each indicator directly
(ADR-0004). The virtual calls of the ports happen once per bar, not per
indicator, so they are negligible.

## Key decisions

| Decision | Rationale | ADR |
|----------|-----------|-----|
| Rolling variance via sum-of-squares; Welford for running stats | one-pass O(1), allocation-free; numeric trade-off accepted and documented | ADR-0001 |
| Ports and adapters, domain ≠ adapters | testability, replaceability, matches the course's example platform | ADR-0002 |
| Prices as `double` (not integer price steps) | indicators are floating-point math anyway; reproducibility via fixed seed | ADR-0003 |
| Concrete engine, no virtual dispatch on the hot path | low-latency, predictable performance | ADR-0004 |
