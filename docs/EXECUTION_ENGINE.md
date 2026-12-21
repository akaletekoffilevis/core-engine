# Execution Engine (Phase 8)

The execution module lives in `include/core/execution/`. It is header-only and has no dependency on events, queues, states, resources, decisions, scheduling, monitoring, UI, database or transport.

## Public types

- `ExecutionId`: typed identifier (`Identifier<ExecutionTag>`).
- `ExecutionStatus`: `Pending`, `Running`, `Completed`, `Failed`, `Cancelled`.
- `ExecutionRecord`: `{ ExecutionId id; ExecutionStatus status; std::any result; Error error; Timestamp started_at; Timestamp finished_at; }`.
- `Executable`: `std::function<Result<std::any>()>`.
- `Executor`: owns an `IClock` and an `IIdGenerator`; manages the lifecycle.

## Semantics

- `submit` rejects an empty callable with `InvalidArgument`; creates a pending record.
- `run_one` returns `NotFound` when no pending task; runs one pending task (Pending→Running→Completed/Failed), sets timestamps. A throwing executable becomes `Failed` with `Internal`.
- `run_all` runs every pending task and returns their records.
- `cancel` marks a pending task as `Cancelled`; returns `InvalidState` for non-pending, `NotFound` for unknown.
- `status`/`record` return `NotFound` for unknown IDs.
- `clear()` resets everything.
- Single-threaded; concurrency is Phase 9.
- No exceptions cross the public API.

## Example

See `tests/integration/execution_run.cpp`.
