# Architecture & Requirements (summary)

This document captures the intent and constraints that shape CORE ENGINE. The authoritative detail remains in the module docs under `docs/` and the ADRs under `docs/adr/`.

## Mission

Build a **generic, modular, extensible C++20 engine** that provides the algorithmic mechanics common to event-driven, stateful, resource-aware, decision-making systems — independent of any business domain, UI, database, or network.

## Non-goals (core)

- No business-specific logic (no elevator/vision/checkout domain in the core).
- No UI, no database, no transport layer.
- No mandatory external dependency (STL first).
- No exceptions crossing the public API.

## Core modules

| Module | Responsibility |
|---|---|
| `common` | Errors/Result, identifiers, clock, metadata, constraints |
| `configuration` | Engine configuration + validation |
| `events` | Event bus/dispatcher/registry, typed handlers |
| `queues` | Generic FIFO / LIFO / priority queues |
| `states` | State machine with guarded transitions |
| `resources` | Resource manager, capacity, reservations |
| `decisions` | Rules, policies, arbitration (first-match / highest-score) |
| `scheduling` | FIFO / priority / dependency-based planning |
| `execution` | Task lifecycle and executor |
| `concurrency` | Thread pool, async executor, sync primitives |
| `monitoring` | Logging, metrics, tracing |

## Design constraints

- **Determinism:** manual clock and deterministic dispatch for reproducible tests.
- **Error model:** `Result<T>` / `VoidResult` everywhere across the public API; the C ABI maps to status codes.
- **Separation:** public API (`include/core/`) vs internal implementation (`src/`).
- **Portability:** Linux / macOS / Windows; GCC / Clang / MSVC; C++20.
- **Extensibility:** interfaces/policies for strategies (queues, scheduling, decisions, clocks, id generators).

## Public surface

- C++: umbrella `core/core.hpp` + module headers; CMake target `core::engine`.
- C ABI: `interoperability/c/include/core_engine/core_engine.h`; CMake target `core::engine_c`; versioned by `CORE_ENGINE_C_ABI_VERSION`. No C++ types cross the boundary.

## Versioning

- SemVer. `0.x`: minors may break, patches fix. Strict SemVer after `1.0`.
- C++ ABI is not guaranteed across compilers/toolchains (rebuild). The C ABI is versioned separately.

## Quality bar

- Unit, integration, concurrency, regression and C ABI smoke tests.
- CI on Linux/macOS/Windows (MSVC/GCC/Clang), static and shared builds.
- Install/package smoke (`find_package` + consumer build) for C++ and C.