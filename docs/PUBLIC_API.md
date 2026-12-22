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

- Default build is static (`CORE_ENGINE_BUILD_SHARED=OFF`).
- Shared builds are supported (`CORE_ENGINE_BUILD_SHARED=ON`) for both `core::engine` and the C ABI facade `core::engine_c`.
- `CORE_ENGINE_API` expands to export/import attributes in shared builds and is empty in static builds. Define `CORE_ENGINE_SHARED` when consuming a shared build (CMake targets set this automatically).
- On MSVC, C4251/C4275 warnings are suppressed for exported classes that intentionally expose STL types; the **C ABI** remains the stable cross-compiler boundary.

## Thread safety

- All core modules are single-threaded unless documented otherwise.
- Concurrency primitives (`core/concurrency/`) follow STL semantics.
- Clients must synchronize access to shared engine instances.

## C ABI surface (stable, versioned)

Header: `interoperability/c/include/core_engine/core_engine.h`  
Target: `core::engine_c`  
ABI version: `CORE_ENGINE_C_ABI_VERSION` (currently 1)

Rules:
- No C++ types, templates, or exceptions cross the boundary.
- Opaque handles + explicit create/destroy.
- Status codes (`core_engine_status_t`) for errors; `core_engine_status_name/message_copy` for buffer-safe messages.
- Additive changes only within an ABI version; breaking changes bump the C ABI version.

Current surface (0.1.0 / ABI 1):
- Version/ABI queries.
- Status name + message copy.
- Sequential ID generator handle (`create/next/destroy`).
- Manual clock handle (`create/now/advance/set/destroy`, nanoseconds).
- State machine handle (`create/add_state/set_initial/add_transition/transition/current/reset/destroy`).
- Engine configuration handle (`create/set_*/validate/destroy`), log-level parse, timestamp formatting.

## ABI

- The C++ ABI is not guaranteed across compiler versions; rebuild against the same toolchain.
- The C ABI above is the stable cross-language/cross-compiler boundary. Language bridges live outside the core and should bind to this facade, not to C++ internals.
