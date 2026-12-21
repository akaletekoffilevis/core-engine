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

## Visibility and linkage

- Default build is static (`CORE_ENGINE_BUILD_SHARED=OFF`).
- Shared builds define `CORE_ENGINE_SHARED` and `CORE_ENGINE_BUILDING` (when building the library) so `CORE_ENGINE_API` expands to `dllexport`/`dllimport`.
- `CORE_ENGINE_API` is empty in static builds.

## Thread safety

- All core modules are single-threaded unless documented otherwise.
- Concurrency primitives (`core/concurrency/`) follow STL semantics.
- Clients must synchronize access to shared engine instances.

## ABI

- The C++ ABI is not guaranteed across compiler versions; rebuild against the same toolchain.
- Future C ABI and language bridges live outside the core (`interoperability/`).
