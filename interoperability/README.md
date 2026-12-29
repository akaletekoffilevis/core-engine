# Interoperability (C ABI)

This directory hosts the stable C ABI facade for CORE ENGINE. It is the only supported boundary for non-C++ consumers.

## What exists

- `c/include/core_engine/core_engine.h` — public C header (no C++ types).
- `c/src/core_engine_c.cpp` — implementation delegating to the C++ core.
- CMake target: `core::engine_c` (static or shared, matching `CORE_ENGINE_BUILD_SHARED`). Installed with the package.

The C facade exposes a versioned ABI (`CORE_ENGINE_C_ABI_VERSION`, currently 1) with opaque handles, status codes, and buffer-safe helpers. It deliberately does **not** expose C++ types, templates, or exceptions across the boundary.

### Current surface

- Version/ABI queries: `core_engine_abi_version`, `core_engine_version_major/minor/patch`, `core_engine_version_string`.
- Status helpers: `core_engine_status_name`, `core_engine_status_message_copy`.
- Sequential ID generator: `core_engine_ids_create/next/destroy`.
- Manual clock (nanoseconds): `core_engine_manual_clock_create/now_ns/advance_ns/set_ns/destroy`.
- State machine: `core_engine_state_machine_create/add_state/set_initial/add_transition/transition/current/reset/destroy`.
- Engine configuration: `core_engine_config_create/set_*/validate/destroy`, `core_engine_log_level_parse`, `core_engine_format_timestamp_ns`.

## Rules

- No C++ types cross the boundary; use primitives, versioned C structs, and opaque handles.
- Explicit create/destroy, error, buffer and version contracts.
- Language bindings (Python, C#, Java, JS, Dart, PHP, etc.) live in separate modules/repos and depend on this contract, never on core internals.

## Status

C ABI facade: present (versioned ABI 1, expanded handle/operation surface). Language bridges: typed wrappers provided for Python, .NET, Node.js, Rust, Go, PHP and Dart under `interoperability/<lang>/`. Python/.NET/Node/Rust include tests; Go/PHP/Dart are provided as source (runtimes not available in this environment) and mirror the documented ABI usage.
