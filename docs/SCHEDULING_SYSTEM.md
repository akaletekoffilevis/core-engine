# Scheduling System (Phase 7)

The scheduling module lives in `include/core/scheduling/`. It is header-only and has no dependency on events, queues, states, resources, decisions, execution, monitoring, UI, database or transport.

## Public types

- `TaskId`: typed identifier (`Identifier<TaskTag>`).
- `ScheduledTask`: `{ TaskId id; int priority; std::vector<TaskId> dependencies; }`.
- `IScheduler`: abstract contract with `schedule(tasks) -> Result<vector<TaskId>>`.
- `FifoScheduler`: preserves input order.
- `PriorityScheduler`: sorts by priority desc, then ID asc.
- `DependencyScheduler`: topological sort (Kahn) with cycle and unknown-dependency detection.

## Semantics

- All schedulers reject duplicate task IDs with `AlreadyExists`.
- `DependencyScheduler` returns `NotFound` for unknown dependencies and `InvalidState` (detail `"dependency cycle"`) for cycles.
- Tie-break in `DependencyScheduler`: priority desc then ID asc when choosing the next ready task.
- Empty input yields an empty plan.
- Single-threaded; concurrency is Phase 9.
- No exceptions cross the public API.

## Example

See `tests/integration/scheduling_plan.cpp`.
