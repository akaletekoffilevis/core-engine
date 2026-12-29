# CORE ENGINE — Benchmarks

Reproducible micro-benchmarks for the core modules. Built with `CORE_ENGINE_BUILD_BENCHMARKS=ON` (no external dependency; uses `std::chrono`).

## Build & run

```sh
cmake -S . -B build/bench -DCORE_ENGINE_BUILD_BENCHMARKS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build/bench --config Release --target core_bench
./build/bench/benchmarks/Release/core_bench   # Windows
# ./build/bench/benchmarks/core_bench          # Linux/macOS
```

## Results (Windows, MSVC 19.44, Release, single thread)

| Scenario | Iterations | Per-op (ms) | Per-op (µs) |
|---|---:|---:|---:|
| Event enqueue + flush (1 event) | 100 000 | 0.00792 | 7.92 |
| State machine transition + reset | 1 000 000 | 0.0000838 | 0.0838 |
| Dependency schedule (4 tasks) | 100 000 | 0.00874 | 8.74 |

Numbers are indicative only; run on your hardware for authoritative values. The benchmark is not a regression gate.

## Notes

- All scenarios use deterministic in-process clocks/generators (no I/O).
- Event bus handler is a no-op returning `VoidResult::ok`.
- Scheduling uses `DependencyScheduler` with 4 tasks and 3 dependencies.