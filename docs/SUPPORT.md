# Support policy

## Platforms (CI)

| OS | Compilers | Status |
|---|---|---|
| Ubuntu (latest) | GCC / Clang (default toolchain) | built & tested in CI |
| macOS (latest) | AppleClang (default toolchain) | built & tested in CI |
| Windows (latest) | MSVC (Visual Studio 2022 toolchain) | built & tested in CI |

CI runs on every push/PR (`.github/workflows/ci.yml`) for both static and shared builds.

## Language / toolchain

- **C++ standard:** C++20 (required).
- **C standard (C ABI tests/header consumers):** C11-compatible compiler.
- **CMake:** 3.20+.

## Build modes

- **Static** (default, `CORE_ENGINE_BUILD_SHARED=OFF`): supported.
- **Shared** (`CORE_ENGINE_BUILD_SHARED=ON`): supported; public symbols are exported via `CORE_ENGINE_API` / `CORE_ENGINE_C_API`. On MSVC, C4251/C4275 are suppressed for exported classes that intentionally expose STL members; the **C ABI** is the stable cross-compiler boundary.

## ABI / compatibility

- **C++ ABI:** not guaranteed across compilers/toolchains; rebuild against the same toolchain.
- **C ABI:** versioned by `CORE_ENGINE_C_ABI_VERSION`; additive within an ABI version. No C++ types cross the boundary.
- **SemVer:** 0.x = minors may break, patches fix; strict SemVer after 1.0.

## Reporting issues

Open an issue with: OS, compiler + version, CMake version, build options, and a minimal reproduction or failing test.