# CORE ENGINE — Multi-language Quick Start

[Français](#démarrage-rapide-multilingue) · [Documentation site](https://akaletekoffilevis.github.io/core-engine/) · [C ABI guide](C_ABI_GUIDE.md) · [Import & usage from other languages](LANGUAGE_BINDINGS.md) · [Public API](PUBLIC_API.md)

---

## English

### Prerequisites

- CMake 3.20+
- A C++20 compiler: MSVC 19.3x+, GCC 12+, Clang 15+ (any C++20-capable toolchain)
- For language bindings below: a C compiler / FFI runtime for that language

### 1. Build the core and the C ABI facade

```sh
# POSIX (Linux / macOS)
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCORE_ENGINE_BUILD_C_ABI=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

```powershell
# Windows PowerShell
cmake -S . -B build -DCORE_ENGINE_BUILD_C_ABI=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

For a shared library (recommended for FFI from Python, .NET, Rust, Node.js, Java, Dart, PHP):

```sh
cmake -S . -B build/shared -DCORE_ENGINE_BUILD_SHARED=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build/shared --config Release
ctest --test-dir build/shared -C Release --output-on-failure
```

### 2. Library artifacts

| Platform | Static | Shared |
|---|---|---|
| Linux | `libcore_engine.a`, `libcore_engine_c.a` | `libcore_engine.so`, `libcore_engine_c.so` |
| macOS | `libcore_engine.a`, `libcore_engine_c.a` | `libcore_engine.dylib`, `libcore_engine_c.dylib` |
| Windows | `core_engine.lib`, `core_engine_c.lib` | `core_engine.dll`, `core_engine_c.dll` |

> **Important for static builds:** `core_engine_c` is implemented in C++. A pure-C executable linking a static build must be linked with the C++ linker (`set_target_properties(app PROPERTIES LINKER_LANGUAGE CXX)` in CMake, or add `-lstdc++` / `-lc++` on GCC/Clang). The CMake package config enables CXX automatically when needed. Using a shared build avoids this entirely.

### 3. Consume from CMake

```cmake
find_package(core_engine CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE core::engine)      # C++20 API
# or
target_link_libraries(my_c_app PRIVATE core::engine_c)  # stable C ABI v1
```

### 4. Language quick starts

All snippets call real exported symbols from `interoperability/c/include/core_engine/core_engine.h` (ABI version 1). They query the version, create a state machine, add states/transitions and perform a legal transition.

#### C++20 (native API)

```cpp
#include "core/core.hpp"
#include <iostream>
#include <memory>
#include <string>

struct OrderCreated { std::string id; };

int main() {
  using namespace core;
  using namespace core::events;

  const auto type = EventType::make("order.created");
  if (!type.has_value()) return 1;

  ManualClock clock;  // deterministic time
  SequentialIdGenerator ids;
  EventBus bus{clock, ids};

  auto handler = std::make_shared<TypedEventHandler<OrderCreated>>(
      type.value(), [](const OrderCreated& order) {
        std::cout << "handled order: " << order.id << '\n';
        return VoidResult::ok({});
      });
  if (!bus.registry().subscribe(type.value(), handler).has_value()) return 1;
  (void)bus.enqueue<OrderCreated>(type.value(), OrderCreated{"order-42"});
  const auto results = bus.flush();
  return (results.has_value() && !results.value().empty()) ? 0 : 1;
}
```

#### C (ABI v1)

```c
#include "core_engine/core_engine.h"
#include <stdio.h>

int main(void) {
  printf("core %s (abi %u)\n", core_engine_version_string(), core_engine_abi_version());
  core_engine_state_machine_t* sm = core_engine_state_machine_create();
  core_engine_status_t st = core_engine_state_machine_add_state(sm, 1, "idle");
  if (st == CORE_ENGINE_OK) st = core_engine_state_machine_add_state(sm, 2, "running");
  if (st == CORE_ENGINE_OK) st = core_engine_state_machine_set_initial(sm, 1);
  if (st == CORE_ENGINE_OK) st = core_engine_state_machine_add_transition(sm, 1, 2);
  if (st == CORE_ENGINE_OK) st = core_engine_state_machine_transition(sm, 2);
  core_engine_state_machine_destroy(sm);
  return st == CORE_ENGINE_OK ? 0 : 1;
}
```

#### Python (`ctypes`, no external dependency)

```python
import ctypes, os

lib = ctypes.CDLL(os.path.abspath("libcore_engine_c.so"))  # .dylib / .dll
lib.core_engine_state_machine_create.restype = ctypes.c_void_p
lib.core_engine_state_machine_destroy.argtypes = [ctypes.c_void_p]
lib.core_engine_state_machine_add_state.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.c_char_p]
lib.core_engine_state_machine_add_state.restype = ctypes.c_int
lib.core_engine_state_machine_set_initial.argtypes = [ctypes.c_void_p, ctypes.c_uint64]
lib.core_engine_state_machine_set_initial.restype = ctypes.c_int
lib.core_engine_state_machine_add_transition.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.c_uint64]
lib.core_engine_state_machine_add_transition.restype = ctypes.c_int
lib.core_engine_state_machine_transition.argtypes = [ctypes.c_void_p, ctypes.c_uint64]
lib.core_engine_state_machine_transition.restype = ctypes.c_int
lib.core_engine_status_name.argtypes = [ctypes.c_int]
lib.core_engine_status_name.restype = ctypes.c_char_p

sm = lib.core_engine_state_machine_create()
try:
    for fn, args in [
        (lib.core_engine_state_machine_add_state, (sm, 1, b"idle")),
        (lib.core_engine_state_machine_add_state, (sm, 2, b"running")),
        (lib.core_engine_state_machine_set_initial, (sm, 1)),
        (lib.core_engine_state_machine_add_transition, (sm, 1, 2)),
        (lib.core_engine_state_machine_transition, (sm, 2)),
    ]:
        st = fn(*args)
        assert st == 0, lib.core_engine_status_name(st).decode()
    print("transition OK")
finally:
    lib.core_engine_state_machine_destroy(sm)
```

#### C# / .NET (`P/Invoke`)

```csharp
using System;
using System.Runtime.InteropServices;

internal static class CoreEngine {
    private const string Lib = "core_engine_c";
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    internal static extern IntPtr core_engine_state_machine_create();
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    internal static extern void core_engine_state_machine_destroy(IntPtr sm);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    internal static extern int core_engine_state_machine_add_state(IntPtr sm, ulong id, string name);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int core_engine_state_machine_set_initial(IntPtr sm, ulong id);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int core_engine_state_machine_add_transition(IntPtr sm, ulong from, ulong to);
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    internal static extern int core_engine_state_machine_transition(IntPtr sm, ulong to);
}

class Program {
    static void Main() {
        IntPtr sm = CoreEngine.core_engine_state_machine_create();
        try {
            int st = CoreEngine.core_engine_state_machine_add_state(sm, 1, "idle");
            st |= CoreEngine.core_engine_state_machine_add_state(sm, 2, "running");
            st |= CoreEngine.core_engine_state_machine_set_initial(sm, 1);
            st |= CoreEngine.core_engine_state_machine_add_transition(sm, 1, 2);
            st |= CoreEngine.core_engine_state_machine_transition(sm, 2);
            if (st != 0) throw new InvalidOperationException("transition failed");
            Console.WriteLine("transition OK");
        } finally { CoreEngine.core_engine_state_machine_destroy(sm); }
    }
}
```

#### Rust (`libloading`)

```rust
use libloading::{Library, Symbol};
use std::ffi::{c_char, c_int, c_void, CString};

fn main() -> Result<(), Box<dyn std::error::Error>> {
    unsafe {
        let lib = Library::new("libcore_engine_c.so")?; // .dylib / core_engine_c.dll
        let create: Symbol<unsafe extern "C" fn() -> *mut c_void> =
            lib.get(b"core_engine_state_machine_create\0")?;
        let destroy: Symbol<unsafe extern "C" fn(*mut c_void)> =
            lib.get(b"core_engine_state_machine_destroy\0")?;
        let add_state: Symbol<unsafe extern "C" fn(*mut c_void, u64, *const c_char) -> c_int> =
            lib.get(b"core_engine_state_machine_add_state\0")?;
        let set_initial: Symbol<unsafe extern "C" fn(*mut c_void, u64) -> c_int> =
            lib.get(b"core_engine_state_machine_set_initial\0")?;
        let add_trans: Symbol<unsafe extern "C" fn(*mut c_void, u64, u64) -> c_int> =
            lib.get(b"core_engine_state_machine_add_transition\0")?;
        let transition: Symbol<unsafe extern "C" fn(*mut c_void, u64) -> c_int> =
            lib.get(b"core_engine_state_machine_transition\0")?;

        let idle = CString::new("idle")?;
        let running = CString::new("running")?;
        let sm = create();
        assert_eq!(add_state(sm, 1, idle.as_ptr()), 0);
        assert_eq!(add_state(sm, 2, running.as_ptr()), 0);
        assert_eq!(set_initial(sm, 1), 0);
        assert_eq!(add_trans(sm, 1, 2), 0);
        assert_eq!(transition(sm, 2), 0);
        destroy(sm);
    }
    Ok(())
}
```

#### Node.js / TypeScript (`koffi`)

```js
import koffi from "koffi";
const lib = koffi.load("./libcore_engine_c.so"); // .dylib / core_engine_c.dll
const name = lib.func("core_engine_status_name", "str", ["int"]);
const create = lib.func("core_engine_state_machine_create", "void *", []);
const destroy = lib.func("core_engine_state_machine_destroy", "void", ["void *"]);
const addState = lib.func("core_engine_state_machine_add_state", "int", ["void *", "uint64", "str"]);
const setInitial = lib.func("core_engine_state_machine_set_initial", "int", ["void *", "uint64"]);
const addTransition = lib.func("core_engine_state_machine_add_transition", "int", ["void *", "uint64", "uint64"]);
const transition = lib.func("core_engine_state_machine_transition", "int", ["void *", "uint64"]);

const sm = create();
try {
  for (const st of [addState(sm, 1, "idle"), addState(sm, 2, "running"),
                    setInitial(sm, 1), addTransition(sm, 1, 2), transition(sm, 2)]) {
    if (st !== 0) throw new Error(name(st));
  }
  console.log("transition OK");
} finally { destroy(sm); }
```

#### Go (`cgo`)

```go
package main
/*
#cgo CFLAGS: -I${SRCDIR}/interoperability/c/include
#cgo LDFLAGS: -L${SRCDIR}/build -lcore_engine_c -lstdc++
#include "core_engine/core_engine.h"
#include <stdlib.h>
*/
import "C"
import (
    "fmt"
    "unsafe"
)

func main() {
    sm := C.core_engine_state_machine_create()
    defer C.core_engine_state_machine_destroy(sm)
    idle, running := C.CString("idle"), C.CString("running")
    defer C.free(unsafe.Pointer(idle))
    defer C.free(unsafe.Pointer(running))
    if C.core_engine_state_machine_add_state(sm, 1, idle) != C.CORE_ENGINE_OK { panic("add idle") }
    if C.core_engine_state_machine_add_state(sm, 2, running) != C.CORE_ENGINE_OK { panic("add running") }
    if C.core_engine_state_machine_set_initial(sm, 1) != C.CORE_ENGINE_OK { panic("initial") }
    if C.core_engine_state_machine_add_transition(sm, 1, 2) != C.CORE_ENGINE_OK { panic("transition def") }
    if C.core_engine_state_machine_transition(sm, 2) != C.CORE_ENGINE_OK { panic("transition") }
    fmt.Println("transition OK")
}
```

#### Java (`JNA`), Dart (`dart:ffi`), PHP (`FFI`)

See the interactive [documentation site](https://akaletekoffilevis.github.io/core-engine/#quickstart) for complete, copyable snippets for Java, Dart/Flutter and PHP, plus the full ABI function reference.

---

## Démarrage rapide multilingue

### Prérequis

- CMake 3.20+
- Un compilateur C++20 (MSVC, GCC ou Clang)
- Pour les liaisons ci-dessous : un compilateur C / un runtime FFI pour le langage cible

### 1. Compiler le cœur et la façade ABI C

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCORE_ENGINE_BUILD_C_ABI=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

Sous Windows PowerShell :

```powershell
cmake -S . -B build -DCORE_ENGINE_BUILD_C_ABI=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Pour une bibliothèque partagée (recommandée pour les appels FFI depuis Python, .NET, Rust, Node.js, Java, Dart ou PHP) :

```sh
cmake -S . -B build/shared -DCORE_ENGINE_BUILD_SHARED=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build/shared --config Release
ctest --test-dir build/shared -C Release --output-on-failure
```

### 2. Artefacts produits

Voir le tableau des noms de fichiers dans la section anglaise ci-dessus.

> **Important pour les compilations statiques :** `core_engine_c` est implémenté en C++. Un exécutable C pur lié statiquement doit utiliser l'éditeur de liens C++ (`set_target_properties(app PROPERTIES LINKER_LANGUAGE CXX)` sous CMake, ou `-lstdc++` / `-lc++` sous GCC/Clang). La configuration du paquet CMake active CXX automatiquement si nécessaire. Une compilation partagée évite cette contrainte.

### 3. Consommer via CMake

```cmake
find_package(core_engine CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE core::engine)      # API C++20
target_link_libraries(my_c_app PRIVATE core::engine_c)  # ABI C v1 stable
```

### 4. Exemples par langage

Tous les extraits ci-dessus appellent de vrais symboles exportés par `interoperability/c/include/core_engine/core_engine.h` (ABI version 1) : requête de version, création d'une machine à états, ajout d'états et de transitions, puis transition légale. Le [site de documentation](https://akaletekoffilevis.github.io/core-engine/) propose une version **française** complète (bouton FR), le mode jour/nuit et des extraits copiables pour **C++, C, Python, C#, Rust, Node.js/TypeScript, Go, Java, Dart/Flutter et PHP**.

Consultez le [guide complet de l'ABI C](C_ABI_GUIDE.md) pour les règles de poignées, les codes de statut, la gestion des tampons et les notes FFI.
