# core-engine (Rust bindings)

Typed Rust wrapper around the CORE ENGINE C ABI (v1) via `libloading`.

## Build & test

```sh
cd interoperability/rust
# ensure core_engine_c.dll/.so/.dylib (and its core dependency) is loadable
CORE_ENGINE_LIB=/abs/path/to/core_engine_c.dll cargo test
```

On Windows, also add the DLL directory to `PATH`.