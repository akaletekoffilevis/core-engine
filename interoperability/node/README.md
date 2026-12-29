# core-engine (Node.js bindings)

Typed JavaScript wrapper around the CORE ENGINE C ABI (v1) via `koffi`.

## Install & test

```sh
cd interoperability/node
npm install
npm test
```

Set `CORE_ENGINE_LIB=/abs/path/to/core_engine_c.dll` (or .so/.dylib) to override discovery.