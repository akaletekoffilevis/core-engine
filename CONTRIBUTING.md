# Contributing

## Ground rules

- Keep the core domain independent of client applications, UI, databases and transport.
- No business-specific code (no Elevator, no Smart FIFO Vision, etc.) in the core.
- Public API must not expose internal implementation types.
- Every behavior change comes with tests.
- Document important architectural choices as ADRs in `docs/adr/`.

## Build

```sh
cmake --preset dev
cmake --build --preset dev
ctest --preset dev
```

## Style

- C++20, warnings enabled.
- Prefer the C++ standard library over external dependencies.
- Follow `.clang-tidy` when present.
