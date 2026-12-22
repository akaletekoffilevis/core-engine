# Changelog

All notable changes to this project will be documented in this file.

The format is based on Keep a Changelog, and this project adheres to Semantic Versioning.

## [Unreleased]

## [0.2.0] - 2026-12-22

### Added
- Extended the stable C ABI facade (ABI 1) with opaque handles and operations for sequential IDs, manual clock, state machine, engine configuration, status helpers, log-level parsing, and timestamp formatting.
- Shared-library support (`CORE_ENGINE_BUILD_SHARED=ON`) with exported public symbols (`CORE_ENGINE_API`, `CORE_ENGINE_C_API`) and Windows runtime DLL handling for tests.
- GitHub Actions CI (Linux/macOS/Windows, static + shared), GitHub Pages docs deployment workflow, and release packaging workflow.
- Documentation site (`docs/site/index.html`): bilingual EN/FR, day/night theme, responsive layout with Tailwind CSS via CDN, 10 language quickstarts, code cookbook, full filterable C ABI reference, 34 use cases, FAQ/glossary, search palette and copy buttons.
- Bilingual and multi-language documentation: `README.fr.md`, `docs/QUICKSTART.md`, `docs/C_ABI_GUIDE.md`, `docs/LANGUAGE_BINDINGS.md` (import & usage examples for Python, C#, Rust, Node.js, Go, Java, Dart/Flutter and PHP), plus `AGENTS.md` handover.
- `docs/ARCHITECTURE.md`, `docs/SUPPORT.md`, expanded `README.md` (34 use cases), updated `CONTRIBUTING.md` and `LICENSE`.

### Fixed
- Pure-C consumers of the static C ABI facade now link the C++ runtime automatically through the installed CMake package config and install smoke test (`enable_language(CXX)`, `LINKER_LANGUAGE CXX`).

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
