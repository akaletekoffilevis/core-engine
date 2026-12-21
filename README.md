# CORE ENGINE

Generic, modular C++20 algorithmic engine for events, decisions, resources and execution.

## Status

Version **0.1.0** (release). Phases 0-12 are complete: foundation types, a deterministic synchronous Event System, generic FIFO/LIFO/priority queues, a generic State System with guarded transitions, a generic Resource System with capacity and reservations, a generic Decision Engine with rules, policies and arbitration, a generic Scheduling System with FIFO, priority and dependency-based planning, a generic Execution Engine with a tracked task lifecycle, concurrency primitives (thread pool, async executor, sync primitives), a generic Monitoring subsystem (logging, metrics, tracing), a stabilized public C++ API (install rules, version/feature macros, visibility macro), and a stable C ABI facade (no language bridges).

## Principles

- A single core, multiple integration surfaces, many independent applications.
- Domain logic is independent from clients, UI, databases and transport.
- Public API is separate from internal implementation.
- The C ABI facade is a stable C contract; language bridges live outside the core.

## Build

```sh
cmake --preset dev
cmake --build --preset dev
ctest --preset dev
```

## C++ usage

```cpp
#include "core/core.hpp"
```

Link against the CMake target `core::engine`.

## C ABI usage

```c
#include "core_engine/core_engine.h"
```

Link against the CMake target `core::engine_c`. The C facade exposes a versioned ABI (`CORE_ENGINE_C_ABI_VERSION`) and no C++ types.

## Layout

- `include/core/` - public C++ API and domain contracts
- `src/` - internal implementation (by module)
- `interoperability/c/` - stable C ABI facade (header + implementation, no language bridges)
- `tests/` - unit / integration / concurrency / regression / C ABI smoke
- `benchmarks/` - reproducible performance scenarios
- `examples/` - small, independent usage samples
- `docs/` - concepts, module docs, decisions (ADR), roadmap, public API

See `docs/PUBLIC_API.md` for the stability policy and `docs/ROADMAP.md` for delivery status.
