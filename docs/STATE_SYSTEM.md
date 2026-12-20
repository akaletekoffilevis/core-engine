# State System (Phase 4)

The state module lives in `include/core/states/`. It is header-only and has no dependency on events, queues, decisions, resources, scheduling, execution, monitoring, UI, database or transport.

## Public types

- `StateId`: typed identifier (`Identifier<StateTag>`).
- `State`: `{ StateId id; std::string name; }`.
- `Transition`: `{ StateId from; StateId to; std::function<bool()> guard; std::function<void()> action; }`. Empty guard means always allowed; empty action means no-op.
- `StateMachine`: owns states, transitions and the current state.

## Semantics

- `add_state` rejects zero ID (`InvalidArgument`), empty name (`ValidationFailed`) and duplicate ID (`AlreadyExists`).
- `add_transition` rejects unknown endpoints (`NotFound`) and duplicate (from,to) pairs (`AlreadyExists`).
- `set_initial` rejects unknown state (`NotFound`).
- `transition(to)` runs the first transition from the current state to `to` whose guard passes: runs its action, then updates current. Returns `InvalidTransition` if none qualifies. Guard/action exceptions are translated to `Internal` and the state is not mutated.
- `can_transition(to)` returns whether a qualifying transition exists.
- `reset()` returns to the initial state; returns `InvalidState` if no initial was set.
- `current()` returns `NotFound` if no current state is set.
- Guards/actions are evaluated in registration order.
- Single-threaded; concurrency is Phase 9.
- No exceptions cross the public API.

## Example

See `examples/task-scheduling/main.cpp` and `tests/integration/state_workflow.cpp`.
