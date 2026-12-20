# Queue System (Phase 3)

The queue module lives in `include/core/queues/`. It is header-only and has no dependency on events, decisions, resources, scheduling, execution, monitoring, UI, database or transport.

## Public types

- `IQueue<T>`: abstract contract with `enqueue`, `dequeue`, `peek`, `size`, `empty`, `capacity`, `snapshot`, `clear`.
- `FifoQueue<T>`: first-in, first-out, backed by `std::deque`.
- `LifoQueue<T>`: last-in, first-out (stack), backed by `std::vector`.
- `PriorityQueue<T, Compare = std::less<T>>`: priority queue, max-heap by default, backed by `std::priority_queue`. A custom comparator changes the order (e.g. `std::greater<T>` for a min-heap).

## Semantics

- Capacity `0` means unbounded; a positive capacity bounds the queue.
- `enqueue` on a full bounded queue returns `ErrorCode::ResourceUnavailable` with detail `"queue is full"` and does not modify the queue.
- `dequeue`/`peek` on an empty queue returns `ErrorCode::NotFound`.
- `snapshot()` returns a copy of the stored elements in storage order: FIFO front-to-back, LIFO most-recent-first, priority heap extraction order (highest priority first). It returns an empty vector if a copy throws.
- `clear()` is `noexcept`.
- `T` must be copyable (required by `peek()` and `snapshot()`). Move-only types are not supported by this contract.
- `size()`, `empty()`, `capacity()` are `noexcept`.
- Single-threaded; concurrency is Phase 9.
- No exceptions cross the public API: allocation/copy failures are translated to `ErrorCode::Internal`.

## Example

See `examples/fifo-processing/main.cpp` and `tests/integration/queue_polymorphism.cpp`.
