# Changelog

All notable changes to this project will be documented in this file.

The format is based on Keep a Changelog, and this project adheres to Semantic Versioning.

## [Unreleased]

### Added
- Extended the stable C ABI facade (ABI 1) with opaque handles and operations for sequential IDs, manual clock, state machine, engine configuration, status helpers, log-level parsing, and timestamp formatting.
- Shared-library support (`CORE_ENGINE_BUILD_SHARED=ON`) with exported public symbols (`CORE_ENGINE_API`, `CORE_ENGINE_C_API`) and Windows runtime DLL handling for tests.
- GitHub Actions CI (Linux/macOS/Windows, static + shared), GitHub Pages docs deployment workflow, and release packaging workflow.
- Documentation site (`docs/site/index.html`), `docs/ARCHITECTURE.md`, `docs/SUPPORT.md`, expanded `README.md` (30+ use cases), updated `CONTRIBUTING.md` and `LICENSE`.

## [0.1.0] - 2026-12-22

### Added
- C++20 core engine library (`core::engine`) with modular public headers under `include/core/`.
- Foundation types: errors/results, identifiers, clock, metadata, constraints, configuration.
- Deterministic synchronous event system (bus, dispatcher, registry, typed handlers).
- Generic queues: FIFO, LIFO, priority.
- State machine with guarded transitions.
- Resource manager with typed reservations and all-or-nothing allocation.
- Decision engine with rules, policies, and arbitration.
- Scheduling (FIFO/priority/dependency planning) and execution engine with task lifecycle.
- Concurrency primitives (thread pool, async executor, sync wrappers).
- Monitoring (logging, metrics, tracing).
- Public API stabilization: version/feature macros, visibility macro, CMake package install/export, smoke tests.
- Stable C ABI facade (`core::engine_c`, `core_engine/core_engine.h`) with versioned ABI; no language bridges.
