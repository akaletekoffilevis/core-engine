# CORE ENGINE

Generic, modular C++20 algorithmic engine for events, decisions, resources and execution.

## Status

Phases 0–11 are complete: foundation types, a deterministic synchronous Event System, generic FIFO/LIFO/priority queues, a generic State System with guarded transitions, a generic Resource System with capacity and reservations, a generic Decision Engine with rules, policies and arbitration, a generic Scheduling System with FIFO, priority and dependency-based planning, a generic Execution Engine with a tracked task lifecycle, concurrency primitives (thread pool, async executor, sync primitives), a generic Monitoring subsystem (logging, metrics, tracing), and a stabilized public API (install rules, version macros, visibility macro, smoke test). Final phase (release) remains.

## Principles

- A single core, multiple integration surfaces, many independent applications.
- Domain logic is independent from clients, UI, databases and transport.
- Public API is separate from internal implementation.
- Future language bridges (C ABI, Python, C#, Java, JS, Dart, PHP) live outside the core.

## Build

```sh
cmake --preset dev
cmake --build --preset dev
ctest --preset dev
```

## Layout

- `include/core/` — public C++ API and domain contracts
- `src/` — internal implementation (by module)
- `tests/` — unit / integration / concurrency / regression
- `benchmarks/` — reproducible performance scenarios
- `examples/` — small, independent usage samples
- `docs/` — architecture, decisions (ADR), and roadmap
- `interoperability/` — future C-ABI / bridge contract (no bindings here)

See `docs/REQUIREMENTS.md` for the full specification.
