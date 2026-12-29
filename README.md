# CORE ENGINE

**CORE ENGINE** is a modular, native **C++20** library that provides the generic mechanics of an execution system — **events, queues, states, resources, decisions, scheduling, execution, and monitoring** — so you can build real products on top of a solid, reusable core instead of rewriting the same orchestration logic for every project.

> One core. Many integration surfaces. Many independent applications.

[![License: MIT](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)

**API:** [docs/PUBLIC_API.md](docs/PUBLIC_API.md) · **Architecture:** [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) · **Benchmarks:** [docs/BENCHMARKS.md](docs/BENCHMARKS.md) · **[Other languages (Python, C#, Rust, Node.js, Go, Java, Dart, PHP)](docs/LANGUAGE_BINDINGS.md)** · **Docs site source:** [`docs/site/index.html`](docs/site/index.html) (deployed to GitHub Pages by `.github/workflows/pages.yml` on push to `main`)

---

## What is this project?

CORE ENGINE is **not** an app, not a framework, and not tied to any business domain. It is a **domain-agnostic engine**: you model your domain (an elevator, a checkout queue, a robot, a workflow, a game…), and CORE ENGINE runs the mechanics (dispatch events, queue work, guard state transitions, reserve resources, decide, schedule, execute, observe).

The core stays independent of clients, UI, databases, and transport. The public API is separated from internals.

## Objectives

- Provide a **single reusable C++ core** for event/decision/resource/execution systems.
- Stay **generic**: no business-specific code in the core.
- Be **deterministic and testable** (manual clock, typed results, explicit validation).
- Be **portable** (C++20, STL-first, no mandatory external dependency).
- Offer a **stable C ABI facade** so other languages can bind to the engine without depending on C++ internals.
- Keep the **public API small, explicit, and versioned**.

## Key features

- **Events** — synchronous event bus/dispatcher with typed handlers and a registry.
- **Queues** — generic FIFO, LIFO and priority queues behind a common interface.
- **States** — state machine with guarded transitions and explicit errors.
- **Resources** — typed resource manager with capacity and all-or-nothing reservations.
- **Decisions** — rule/policy engine with arbitration (first-match, highest-score, …).
- **Scheduling** — FIFO, priority and dependency-based planning.
- **Execution** — tracked task lifecycle (pending → running → done/failed/cancelled).
- **Concurrency** — thread pool, async executor, sync primitives.
- **Monitoring** — logging, metrics, tracing hooks.
- **Reliability model** — `Result`/`VoidResult` typed errors (no exceptions across the public API).
- **C ABI facade** — versioned C contract (`core_engine/core_engine.h`) with opaque handles; no C++ types across the boundary.

## Quick start

### Requirements

- A C++20 compiler (MSVC, GCC, or Clang)
- CMake 3.20+

### Build & test

```sh
# configure + build + test
cmake --preset dev
cmake --build --preset dev
ctest --preset dev --output-on-failure
```

On Windows PowerShell, use `;` instead of `&&`.

### CMake options

| Option | Default | Description |
|---|---:|---|
| `CORE_ENGINE_BUILD_TESTS` | `ON` | Build unit/integration/concurrency/regression/C ABI tests |
| `CORE_ENGINE_BUILD_EXAMPLES` | `ON` | Build small usage samples |
| `CORE_ENGINE_BUILD_BENCHMARKS` | `OFF` | Build benchmarks |
| `CORE_ENGINE_BUILD_C_ABI` | `ON` | Build the stable C ABI facade (`core::engine_c`) |
| `CORE_ENGINE_BUILD_SHARED` | `OFF` | Build shared libraries (OFF = static, default) |

Shared build example:

```sh
cmake -S . -B build/shared -DCORE_ENGINE_BUILD_SHARED=ON
cmake --build build/shared --config Release
ctest --test-dir build/shared -C Release --output-on-failure
```

## Usage (C++)

```cpp
#include "core/core.hpp"
#include <cassert>

int main() {
  core::SequentialIdGenerator ids;
  core::ManualClock clock; // deterministic time

  core::events::EventBus bus(clock, ids);
  auto type = core::events::EventType::make("job.ready").value();

  // register a typed handler, publish/dispatch events, drain() ...
  // see examples/ for complete programs.
}
```

Link against the CMake target **`core::engine`**.

```cmake
find_package(core_engine CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE core::engine)
```

## Usage (C ABI)

```c
#include "core_engine/core_engine.h"
#include <stdio.h>

int main(void) {
  printf("core %s (abi %u)\n", core_engine_version_string(), core_engine_abi_version());

  core_engine_state_machine_t* sm = core_engine_state_machine_create();
  core_engine_state_machine_add_state(sm, 1, "idle");
  core_engine_state_machine_add_state(sm, 2, "running");
  core_engine_state_machine_set_initial(sm, 1);
  core_engine_state_machine_add_transition(sm, 1, 2);
  core_engine_state_machine_transition(sm, 2);
  core_engine_state_machine_destroy(sm);
  return 0;
}
```

Link against **`core::engine_c`**. The C facade exposes a versioned ABI (`CORE_ENGINE_C_ABI_VERSION`) and **no C++ types**. See [interoperability/README.md](interoperability/README.md), [docs/C_ABI_GUIDE.md](docs/C_ABI_GUIDE.md), and [docs/LANGUAGE_BINDINGS.md](docs/LANGUAGE_BINDINGS.md) for complete import/usage examples in **Python, C#, Rust, Node.js, Go, Java, Dart and PHP**.

## 30+ example use cases

The core is domain-agnostic. Here are concrete systems you can build on top of it (you define the domain rules; CORE ENGINE runs the mechanics):

1. **Elevator / lift dispatching** — schedule cars, manage door/motion states, arbitrate requests.
2. **Smart queue / FIFO vision** — fair queuing for retail, clinics, service counters.
3. **Order processing pipeline** — validate → reserve stock → pay → fulfill with guarded states.
4. **Workflow / approval engine** — multi-step approvals with transitions and audit events.
5. **Job scheduler** — priority/dependency-aware background job planning and execution.
6. **Task orchestration (CI/build)** — run tasks in dependency order, track lifecycle.
7. **IoT device command routing** — dispatch commands/events to devices, track device states.
8. **Telemetry ingestion pipeline** — queue, prioritize and process sensor events.
9. **Game loop action system** — event-driven actions, cooldown/resource management.
10. **Chat/message routing** — route, queue and moderate messages by rules.
11. **Notification & alert fan-out** — decide channels, queue delivery, track state.
12. **Rate-limited request handling** — queue and schedule work under capacity constraints.
13. **Resource booking** — reserve rooms, vehicles, machines with all-or-nothing allocation.
14. **Print / render farm dispatch** — queue jobs, allocate workers/GPUs, execute.
15. **Media transcoding pipeline** — staged jobs with dependencies and progress states.
16. **ETL / data processing steps** — dependency-based scheduling and monitored execution.
17. **Robotics command sequencing** — stateful command execution with safety guards.
18. **Traffic/light coordination (simulation)** — deterministic state machines + scheduling.
19. **Call-center / ticket routing** — priority queues and rule-based assignment.
20. **Inventory reservation** — reserve/release stock atomically across items.
21. **Payment & retry workflows** — guarded state transitions with timeout/retry decisions.
22. **Simulation tick engine** — deterministic clock-driven event processing.
23. **Rule-based recommendation/decision service** — score and arbitrate options.
24. **Feature-flag / rollout decisioning** — policy-based decisions with traceable rules.
25. **Document processing pipeline** — ingest → classify → extract → validate → publish.
26. **Backoffice batch processing** — queued batch jobs with monitoring/metrics.
27. **Booking & appointment system** — resource/time slot reservation and state tracking.
28. **Warehouse picking/dispatch** — prioritize picks, allocate stations, track execution.
29. **Smart home automation rules** — event-driven rules over device states.
30. **Network packet/event lab** — deterministic event handling and scheduling experiments.
31. **Fleet management assignment** — match tasks to vehicles/drivers by rules and capacity.
32. **Customer-support triage & escalation** — classify, prioritize, route, escalate.
33. **Access control / authorization decisions** — policy/rule decisions with auditable outcomes.
34. **Download/upload manager** — queued transfers with priorities, retries and state.

See runnable samples in [`examples/`](examples/) (`basic_events`, `fifo_processing`, `resource_management`, `task_scheduling`).

## Project layout

```text
include/core/        public C++ API (domain contracts)
src/                 internal implementation (by module)
interoperability/c/  stable C ABI facade (header + impl, no language bridges)
tests/               unit / integration / concurrency / regression / c_api
benchmarks/          reproducible performance scenarios
examples/            small, independent usage samples
docs/                architecture, module docs, ADRs, roadmap, public API, site
.github/workflows/   CI (build/test) + GitHub Pages docs deploy
```

## Documentation

- [Architecture & requirements](docs/ARCHITECTURE.md)
- [Public API & stability policy](docs/PUBLIC_API.md)
- [Core concepts](docs/CORE_CONCEPTS.md) and per-module docs in [`docs/`](docs/)
- [Roadmap](docs/ROADMAP.md) · [Changelog](CHANGELOG.md) · [ADRs](docs/adr/)
- [Multi-language quick start](docs/QUICKSTART.md) · [C ABI guide](docs/C_ABI_GUIDE.md) · [Import & usage from other languages](docs/LANGUAGE_BINDINGS.md)
- [C ABI facade](interoperability/README.md)
- [Compiler/platform support policy](docs/SUPPORT.md)

## Contributing

Contributions are welcome. Please read [CONTRIBUTING.md](CONTRIBUTING.md) before opening a PR.

- Keep the core domain-independent.
- No exceptions across the public API / C ABI.
- Every behavior change comes with tests.
- Document important architectural choices as ADRs.

## License

[MIT](LICENSE) © 2026 core-engine contributors.