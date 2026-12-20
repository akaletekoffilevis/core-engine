# Resource System (Phase 5)

The resource module lives in `include/core/resources/`. It is header-only and has no dependency on events, queues, states, decisions, scheduling, execution, monitoring, UI, database or transport.

## Public types

- `ResourceId`: typed identifier (`Identifier<ResourceTag>`).
- `ReservationId`: typed identifier (`Identifier<ReservationTag>`).
- `Resource`: `{ ResourceId id; std::string name; std::size_t capacity; std::size_t available; }`.
- `Reservation`: `{ ReservationId id; ResourceId resource; std::size_t amount; std::string holder; }`.
- `ResourceManager`: owns resources and reservations.

## Semantics

- `add_resource` rejects zero ID (`InvalidArgument`), empty name (`ValidationFailed`), zero capacity (`ValidationFailed`) and duplicate ID (`AlreadyExists`).
- `reserve(resource, amount, holder)` returns `NotFound` for unknown resource, `InvalidArgument` for zero amount, `ResourceUnavailable` (detail `"insufficient capacity"`) when available < amount. On success it creates a reservation and decrements available (all-or-nothing).
- `release(reservation)` restores available units and removes the reservation. Unknown reservation → `NotFound`; double release → `AlreadyExists`.
- `available`/`capacity`/`resource` return `NotFound` for unknown resources.
- `clear()` resets everything.
- Single-threaded; concurrency is Phase 9.
- No exceptions cross the public API.

## Example

See `examples/resource-management/main.cpp` and `tests/integration/resource_allocation.cpp`.
