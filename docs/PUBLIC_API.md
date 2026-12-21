# Public API (Phase 11)

## Stability policy

- The public API lives under `include/core/` and is versioned with `CORE_ENGINE_VERSION_MAJOR.MINOR.PATCH` (currently 0.1.0).
- During 0.x, minor versions may introduce breaking changes; patch versions are bug fixes only.
- After 1.0, the API follows semantic versioning: breaking changes bump major, additions bump minor, fixes bump patch.
- Deprecation: use `CORE_ENGINE_DEPRECATED("reason")` on a declaration; deprecated APIs remain for at least one minor release before removal.

## Include paths

- Umbrella header: `#include "core/core.hpp"`.
- Module headers: `#include "core/<module>/<Header>.hpp"` (e.g. `core/events/Event.hpp`).
- Version: `#include "core/version.hpp"`.

## Version and feature checks

- `CORE_ENGINE_VERSION_MAJOR` / `MINOR` / `PATCH` / `CORE_ENGINE_VERSION_STRING` expose the compiled version.
- `core::version()` returns the same version at runtime.
- `CORE_ENGINE_HAS_PUBLIC_API` is defined as `1` for compile-time feature checks.

## Visibility and linkage

- Only static builds are supported in 0.1.0 (`CORE_ENGINE_BUILD_SHARED` is reserved for a future release).
- `CORE_ENGINE_API` is empty in the supported static configuration.
- Shared-library support (with exported symbols) is deferred to a later phase.

## Thread safety

- All core modules are single-threaded unless documented otherwise.
- Concurrency primitives (`core/concurrency/`) follow STL semantics.
- Clients must synchronize access to shared engine instances.

## ABI

- The C++ ABI is not guaranteed across compiler versions; rebuild against the same toolchain.
- A stable C ABI facade is provided under `interoperability/c/` (header `core_engine/core_engine.h`, CMake target `core::engine_c`). It exposes only C primitives/pointers and no C++ types; its ABI is versioned by `CORE_ENGINE_C_ABI_VERSION`. Language bridges live outside the core and should bind to this facade, not to C++ internals.
