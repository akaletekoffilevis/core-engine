# core-engine (.NET bindings)

Typed C# wrapper around the CORE ENGINE C ABI (v1) using P/Invoke.

## Build & test

```sh
cd interoperability/dotnet
dotnet build
# copy core_engine_c.dll + core_engine.dll next to the test output, then:
dotnet run --project tests/CoreEngine.Tests/CoreEngine.Tests.csproj
```

Set `CORE_ENGINE_LIB` is not used; ensure the native DLLs are on the load path.