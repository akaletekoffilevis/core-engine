# Monitoring (Phase 10)

The monitoring module lives in `include/core/monitoring/`. It is header-only and has no dependency on events, queues, states, resources, decisions, scheduling, execution, concurrency, UI, database or transport.

## Public types

- `LogLevel`: reused from configuration (`Off, Error, Warning, Info, Debug, Trace`).
- `LogEntry`: `{ Timestamp timestamp; LogLevel level; std::string message; Metadata context; }`.
- `ILogger`: contract with `log(level, message, context)` and `entries()`.
- `InMemoryLogger`: stores entries; for tests and in-process use.
- `MetricsCollector`: counters (int64), gauges (double), histograms (vector<double>), durations (vector<Timestamp>), timers (start/stop).
- `Span`: `{ uint64 id; uint64 parent; std::string name; Timestamp start; Timestamp end; Metadata attributes; bool ended; }`.
- `ITracer`: contract with `start_span`, `end_span`, `spans()`.
- `InMemoryTracer`: stores completed spans.
- `MonitoringHub`: aggregates logger, metrics and tracer behind an injected `IClock`.

## Semantics

- `InMemoryLogger::log` stores a `LogEntry` stamped with `clock.now()`.
- Metrics queries return 0/empty for unknown names.
- `start_timer` returns a handle (1-based; 0 = invalid); `stop_timer` records elapsed duration.
- `InMemoryTracer::start_span` creates a span with `start = clock.now()`; `end_span` sets `end` and `ended = true`, then stores it.
- Single-threaded; concurrency primitives are available for client use.
- No exceptions cross the public API for engine operations.

## Example

See `tests/integration/monitoring_flow.cpp` and `tests/unit/monitoring_monitoring.cpp`.
