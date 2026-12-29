# core-engine (Go bindings)

Typed Go wrapper around the CORE ENGINE C ABI (v1) via cgo.

## Build

Requires Go and a C toolchain (gcc/clang) plus the shared library.

```sh
cd interoperability/go
# ensure core_engine_c.dll/.so/.dylib (and core dependency) is on the linker path
go build ./...
```

Set `CORE_ENGINE_LIB` is not used by this wrapper; adjust the `#cgo LDFLAGS` path in `coreengine.go` for your build.