# C ABI Guide — `core_engine/core_engine.h`

[Français](#guide-de-labi-c) · [Public API](PUBLIC_API.md) · [Quick start](QUICKSTART.md) · [Using & importing from other languages](LANGUAGE_BINDINGS.md) · [Interactive reference](https://akaletekoffilevis.github.io/core-engine/#abi)

---

## English

### Purpose and scope

The C ABI facade (`core::engine_c` / `interoperability/c/include/core_engine/core_engine.h`) is the **stable, versioned binary boundary** of CORE ENGINE. It lets C programs and foreign-language FFI bindings consume the engine without ever depending on C++ name mangling, templates, classes, RTTI or exceptions.

- Header: `interoperability/c/include/core_engine/core_engine.h`
- CMake target: `core::engine_c`
- ABI version macro: `CORE_ENGINE_C_ABI_VERSION` — currently **1**
- Library semver: `core_engine_version_*` — currently **0.2.0**
- No language bridges live inside the core. Bridges (Python, .NET, Rust, Node.js, Go, Java, Dart, PHP…) are separate consumers of this contract.

### Contract rules

1. **Opaque handles.** `core_engine_ids_t`, `core_engine_manual_clock_t`, `core_engine_state_machine_t`, `core_engine_config_t` are incomplete C struct types. Create with `*_create`, release with `*_destroy`. Never `malloc`, copy, cast or inspect their memory. `*_destroy(NULL)` is safe.
2. **Status codes.** Fallible operations return `core_engine_status_t`; `CORE_ENGINE_OK == 0`. Use `core_engine_status_name()` for a static symbolic name and `core_engine_status_message_copy()` for a human-readable message.
3. **Buffer-safe strings.** Functions that write into caller memory take `(char* buf, size_t buf_size)`. They NUL-terminate when `buf_size > 0`, never write past `buf_size`, and return the number of bytes that *would* be written **excluding** the NUL terminator (like `snprintf`). To get a complete string: call with `buf = NULL, buf_size = 0`, allocate `needed + 1`, then call again.
4. **Exact integer widths.** IDs are `uint64_t`, nanosecond timestamps are `int64_t`, counts and buffer sizes are `size_t`. Declare the same widths in FFI signatures.
5. **Ownership of strings.** `const char*` returned by `core_engine_version_string()` and `core_engine_status_name()` points to static library-owned storage — **never free it**. `const char*` passed *into* functions must be NUL-terminated UTF-8 and stays valid for the duration of the call.
6. **Additive evolution.** Within ABI version 1, new functions and status codes may be added; existing signatures and semantics do not change. Breaking changes bump `CORE_ENGINE_C_ABI_VERSION`.
7. **Thread safety.** A single handle must not be used concurrently from multiple threads without external synchronization. Distinct handles are independent.

### Status codes

| Enum | # | Meaning |
|---|---:|---|
| `CORE_ENGINE_OK` | 0 | Success |
| `CORE_ENGINE_INVALID_ARGUMENT` | 1 | Null pointer, invalid handle or out-of-range argument |
| `CORE_ENGINE_NOT_FOUND` | 2 | Requested entity does not exist |
| `CORE_ENGINE_ALREADY_EXISTS` | 3 | Entity with this identifier is already registered |
| `CORE_ENGINE_INVALID_STATE` | 4 | Operation not allowed in the current state |
| `CORE_ENGINE_INVALID_TRANSITION` | 5 | No transition, or guard rejected the transition |
| `CORE_ENGINE_RESOURCE_UNAVAILABLE` | 6 | Capacity exhausted or queue full |
| `CORE_ENGINE_VALIDATION_FAILED` | 7 | Input failed validation (e.g. empty name) |
| `CORE_ENGINE_CONFIGURATION_ERROR` | 8 | Invalid configuration combination |
| `CORE_ENGINE_CANCELLED` | 9 | Operation was cancelled |
| `CORE_ENGINE_TIMEOUT` | 10 | Deadline exceeded |
| `CORE_ENGINE_EXECUTION_FAILED` | 11 | Executable task failed |
| `CORE_ENGINE_CONCURRENCY_ERROR` | 12 | Synchronization or concurrency violation |
| `CORE_ENGINE_INTERNAL` | 13 | Internal failure or allocation error |

The enum mirrors `core::ErrorCode` one-to-one.

### Function reference (ABI 1)

#### Version & ABI

```c
uint32_t core_engine_abi_version(void);
uint32_t core_engine_version_major(void);
uint32_t core_engine_version_minor(void);
uint32_t core_engine_version_patch(void);
const char* core_engine_version_string(void);
```

#### Status helpers

```c
const char* core_engine_status_name(core_engine_status_t status);
size_t core_engine_status_message_copy(core_engine_status_t status, char* buf, size_t buf_size);
```

#### Sequential ID generator

```c
core_engine_ids_t* core_engine_ids_create(uint64_t start);
void core_engine_ids_destroy(core_engine_ids_t* ids);
core_engine_status_t core_engine_ids_next(core_engine_ids_t* ids, uint64_t* out_value);
```

#### Manual clock (nanoseconds)

```c
core_engine_manual_clock_t* core_engine_manual_clock_create(int64_t start_ns);
void core_engine_manual_clock_destroy(core_engine_manual_clock_t* clock);
int64_t core_engine_manual_clock_now_ns(core_engine_manual_clock_t* clock);
core_engine_status_t core_engine_manual_clock_advance_ns(core_engine_manual_clock_t* clock, int64_t delta_ns);
core_engine_status_t core_engine_manual_clock_set_ns(core_engine_manual_clock_t* clock, int64_t value_ns);
```

`ManualClock` is monotonic: `set_ns` never moves backwards and negative `advance_ns` deltas are rejected/ignored.

#### State machine

```c
core_engine_state_machine_t* core_engine_state_machine_create(void);
void core_engine_state_machine_destroy(core_engine_state_machine_t* sm);
core_engine_status_t core_engine_state_machine_add_state(core_engine_state_machine_t* sm, uint64_t state_id, const char* name);
core_engine_status_t core_engine_state_machine_set_initial(core_engine_state_machine_t* sm, uint64_t state_id);
core_engine_status_t core_engine_state_machine_add_transition(core_engine_state_machine_t* sm, uint64_t from_state_id, uint64_t to_state_id);
core_engine_status_t core_engine_state_machine_transition(core_engine_state_machine_t* sm, uint64_t to_state_id);
core_engine_status_t core_engine_state_machine_current(const core_engine_state_machine_t* sm, uint64_t* out_state_id);
core_engine_status_t core_engine_state_machine_reset(core_engine_state_machine_t* sm);
```

`state_id` must be non-zero and `name` non-empty. Guards and actions from the C++ `StateMachine` do not cross the C ABI boundary.

#### Engine configuration

```c
core_engine_config_t* core_engine_config_create(void);
void core_engine_config_destroy(core_engine_config_t* config);
core_engine_status_t core_engine_config_set_execution_mode(core_engine_config_t*, core_engine_execution_mode_t);
core_engine_status_t core_engine_config_set_worker_count(core_engine_config_t*, uint32_t);
core_engine_status_t core_engine_config_set_max_queue_capacity(core_engine_config_t*, size_t);
core_engine_status_t core_engine_config_set_max_execution_time_ms(core_engine_config_t*, int64_t);
core_engine_status_t core_engine_config_set_log_level(core_engine_config_t*, core_engine_log_level_t);
core_engine_status_t core_engine_config_set_metrics_enabled(core_engine_config_t*, int);
core_engine_status_t core_engine_config_validate(const core_engine_config_t*);
core_engine_status_t core_engine_log_level_parse(const char* text, core_engine_log_level_t* out_level);
size_t core_engine_format_timestamp_ns(int64_t ns, char* buf, size_t buf_size);
```

Enums:

```c
typedef enum core_engine_execution_mode {
  CORE_ENGINE_EXEC_SYNC = 0,
  CORE_ENGINE_EXEC_ASYNC = 1
} core_engine_execution_mode_t;

typedef enum core_engine_log_level {
  CORE_ENGINE_LOG_OFF = 0,
  CORE_ENGINE_LOG_ERROR = 1,
  CORE_ENGINE_LOG_WARNING = 2,
  CORE_ENGINE_LOG_INFO = 3,
  CORE_ENGINE_LOG_DEBUG = 4,
  CORE_ENGINE_LOG_TRACE = 5
} core_engine_log_level_t;
```

### Calling conventions & linking

- **Calling convention:** the platform's standard C ABI (cdecl on Unix x86-64, default x64 convention on Windows). Do not use `stdcall` on x64.
- **Shared builds:** build with `-DCORE_ENGINE_BUILD_SHARED=ON`. Keep `core_engine_c.dll` / `libcore_engine_c.dylib` / `libcore_engine_c.so` next to the executable or on the dynamic loader path. `CORE_ENGINE_C_SHARED` controls `__declspec(dllimport)` / `__attribute__((visibility("default")))`; CMake imported targets define it automatically.
- **Static builds:** `core_engine_c` contains C++ code. Link your consumer with a C++ linker so the C++ runtime (`libstdc++` / `libc++` / MSVC CRT) is included. In CMake: `set_target_properties(my_c_app PROPERTIES LINKER_LANGUAGE CXX)`. The installed `core_engine` package config enables CXX automatically for pure-C consumers.

### Buffer example

```c
#include "core_engine/core_engine.h"
#include <stdlib.h>
#include <stdio.h>

int main(void) {
  const core_engine_status_t st = CORE_ENGINE_INVALID_TRANSITION;
  const size_t needed = core_engine_status_message_copy(st, NULL, 0);
  char* message = (char*)malloc(needed + 1);
  if (!message) return 1;
  core_engine_status_message_copy(st, message, needed + 1);
  printf("%s: %s\n", core_engine_status_name(st), message);
  free(message);
  return 0;
}
```

---

## Guide de l'ABI C

### Objectif et périmètre

La façade ABI C (`core::engine_c` / `interoperability/c/include/core_engine/core_engine.h`) est la **frontière binaire stable et versionnée** de CORE ENGINE. Elle permet à des programmes C et à des liaisons FFI dans d'autres langages d'utiliser le moteur sans jamais dépendre du mangling C++, des templates, des classes, du RTTI ou des exceptions.

- En-tête : `interoperability/c/include/core_engine/core_engine.h`
- Cible CMake : `core::engine_c`
- Macro de version d'ABI : `CORE_ENGINE_C_ABI_VERSION` — actuellement **1**
- Version sémantique de la bibliothèque : `core_engine_version_*` — actuellement **0.2.0**
- Aucun pont de langage n'est inclus dans le cœur : les ponts (Python, .NET, Rust, Node.js, Go, Java, Dart, PHP…) sont des consommateurs indépendants de ce contrat.

### Règles du contrat

1. **Poignées opaques.** `core_engine_ids_t`, `core_engine_manual_clock_t`, `core_engine_state_machine_t` et `core_engine_config_t` sont des types C incomplets. Créez-les avec `*_create` et libérez-les avec `*_destroy`. Ne jamais allouer, copier, convertir ni inspecter leur mémoire. `*_destroy(NULL)` est sans effet.
2. **Codes de statut.** Les opérations fallibles retournent `core_engine_status_t` ; `CORE_ENGINE_OK == 0`. Utilisez `core_engine_status_name()` pour le nom symbolique statique et `core_engine_status_message_copy()` pour un message lisible.
3. **Tampons sûrs.** Les fonctions qui écrivent dans la mémoire de l'appelant prennent `(char* buf, size_t buf_size)`. Elles ajoutent un NUL si `buf_size > 0`, n'écrivent jamais au-delà de `buf_size` et retournent la longueur qui *serait* écrite **hors NUL terminal** (comme `snprintf`). Pour obtenir la chaîne complète : appeler avec `buf = NULL, buf_size = 0`, allouer `needed + 1`, puis rappeler.
4. **Largeurs entières exactes.** Les IDs sont `uint64_t`, les horodatages en nanosecondes `int64_t`, les compteurs et tailles `size_t`. Respectez ces déclarations dans vos FFI.
5. **Propriété des chaînes.** Les `const char*` retournés par `core_engine_version_string()` et `core_engine_status_name()` pointent vers un stockage statique possédé par la bibliothèque — **ne jamais les libérer**. Les `const char*` passés en argument doivent être en UTF-8 terminé par NUL et restent valides pendant la durée de l'appel.
6. **Évolution additive.** Dans la version d'ABI 1, de nouvelles fonctions et de nouveaux codes de statut peuvent être ajoutés ; les signatures et sémantiques existantes ne changent pas. Toute rupture incrémente `CORE_ENGINE_C_ABI_VERSION`.
7. **Thread safety.** Une poignée ne doit pas être utilisée simultanément par plusieurs threads sans synchronisation externe. Les poignées distinctes sont indépendantes.

### Codes de statut

Voir le tableau de la section anglaise ci-dessus (14 codes, correspondance un pour un avec `core::ErrorCode`).

### Fonctions exportées (ABI 1)

Les groupes et signatures complets sont listés dans la section anglaise et dans la [référence interactive du site](https://akaletekoffilevis.github.io/core-engine/#abi) (filtrable, avec descriptions EN/FR).

### Convention d'appel et liaison

- **Convention d'appel :** ABI C standard de la plateforme (cdecl sur Unix x86-64, convention x64 par défaut sur Windows). N'utilisez pas `stdcall` sur x64.
- **Compilations partagées :** `-DCORE_ENGINE_BUILD_SHARED=ON`. Gardez `core_engine_c.dll` / `libcore_engine_c.dylib` / `libcore_engine_c.so` à côté de l'exécutable ou dans le chemin du chargeur dynamique.
- **Compilations statiques :** `core_engine_c` contient du code C++. Liez votre consommateur avec un éditeur de liens C++ pour inclure le runtime C++ (`libstdc++` / `libc++` / CRT MSVC). Sous CMake : `set_target_properties(my_c_app PROPERTIES LINKER_LANGUAGE CXX)`. Le paquet CMake installé active CXX automatiquement pour les consommateurs C purs.
