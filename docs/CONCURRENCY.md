# Concurrency (Phase 9)

The concurrency module lives in `include/core/concurrency/`. It is header-only and has no dependency on events, queues, states, resources, decisions, scheduling, execution, monitoring, UI, database or transport.

## Public types

- `ThreadPool`: owns worker threads; `submit(callable)` returns `std::future<R>`; destructor joins.
- `AsyncExecutor`: runs an `Executable` through an `Executor` on a `ThreadPool`.
- `Mutex`, `SharedMutex`: aliases for `std::mutex`/`std::shared_mutex`.
- `LockGuard<M>`, `SharedLockGuard<M>`: RAII lock guards.
- `ConditionVariable`: alias for `std::condition_variable`.
- `Semaphore`: alias for `std::counting_semaphore<>`.
- `Latch`: alias for `std::latch`.
- `Barrier`: alias for `std::barrier<>`.
- `AtomicCounter`: thin wrapper around `std::atomic<std::size_t>`.

## Semantics

- `ThreadPool` with 1 worker runs tasks sequentially (deterministic tests).
- `AsyncExecutor::submit_async` returns a future resolving to the execution record. The returned future captures references to the `Executor` and `ThreadPool`; both must outlive the future (and `.get()`).
- `AsyncExecutor` is not safe for concurrent `submit_async` calls because `Executor`/`IIdGenerator` are not thread-safe.
- Primitives follow STL semantics; construction may throw `std::system_error`.
- Single-threaded components of the core remain non-thread-safe; concurrency primitives are provided for client use and future phases.
- No exceptions cross the engine's `Result`-based APIs; sync primitives follow STL rules.

## Example

See `tests/integration/concurrency_pool.cpp` and `tests/unit/concurrency_primitives.cpp`.
