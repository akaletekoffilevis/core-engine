# Contributing to CORE ENGINE

Thanks for considering a contribution.

## Ground rules

- Keep the core domain-independent: no UI, no database, no transport, no business-specific code (no Elevator, no Smart FIFO Vision, etc.).
- Public API stays under `include/core/` (C++) and `interoperability/c/include/` (C ABI). Do not expose internal implementation types.
- No exceptions across the public API / C ABI boundary; use `Result`/`VoidResult` (C++) or status codes (C).
- Every behavior change comes with tests (unit/integration/regression as appropriate).
- Document important architectural choices as ADRs in `docs/adr/`.

## Build

```sh
cmake --preset dev
cmake --build --preset dev
ctest --preset dev --output-on-failure
```

Useful options:

```sh
cmake --preset dev -DCORE_ENGINE_BUILD_SHARED=ON   # shared libraries
cmake --preset dev -DCORE_ENGINE_BUILD_C_ABI=OFF   # disable C facade
```

## Project layout

- `include/core/` — public C++ API
- `src/` — internal implementation
- `interoperability/c/` — stable C ABI facade (no language bridges)
- `tests/` — tests (`unit/`, `integration/`, `concurrency/`, `regression/`, `c_api/`)
- `examples/` — small usage samples
- `docs/` — concepts, module docs, ADRs, roadmap, public API

## Style

- C++20, warnings enabled.
- Prefer the C++ standard library over external dependencies.
- Follow `.clang-format` / `.clang-tidy` when present.
- Keep changes small and consistent with existing naming/structure.

## Pull requests

- Describe the problem and the module(s) affected.
- Include/mention tests you ran.
- For public API or C ABI changes, update `docs/PUBLIC_API.md` and `CHANGELOG.md`.