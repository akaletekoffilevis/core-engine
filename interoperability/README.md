# Interoperability (C ABI)

This directory hosts the stable C ABI facade for CORE ENGINE. It is the only supported boundary for non-C++ consumers.

## What exists

- `c/include/core_engine/core_engine.h` — public C header (no C++ types).
- `c/src/core_engine_c.cpp` — implementation delegating to the C++ core.
- CMake target: `core::engine_c` (static). Installed with the package.

The C facade exposes a versioned ABI (`CORE_ENGINE_C_ABI_VERSION`) and version/query functions. It deliberately does **not** expose C++ types, templates, or exceptions across the boundary.

## Rules

- No C++ types cross the boundary; use primitives, versioned C structs, and opaque handles.
- Explicit create/destroy, error, buffer and version contracts.
- Language bindings (Python, C#, Java, JS, Dart, PHP, etc.) live in separate modules/repos and depend on this contract, never on core internals.

## Status

C ABI facade: present (version/ABI surface, 0.1.0). Language bridges: out of scope for now (separate evolution).
