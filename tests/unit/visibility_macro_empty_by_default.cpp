#include "core/version.hpp"

// CORE_ENGINE_API must be defined in both static and shared builds.
#if !defined(CORE_ENGINE_API)
#error "CORE_ENGINE_API must be defined"
#endif

#if !defined(CORE_ENGINE_DEPRECATED)
#error "CORE_ENGINE_DEPRECATED must be defined"
#endif

// In a static build the macro expands to nothing, so a local definition proves
// it is usable in declarations. In a shared build the macro expands to a
// dllimport attribute for consumers, so a definition here would be invalid;
// the "defined" checks above plus successful compilation of this TU are enough.
#if !defined(CORE_ENGINE_SHARED)
CORE_ENGINE_API void core_engine_visibility_macro_probe();
CORE_ENGINE_API void core_engine_visibility_macro_probe() {}
#endif

int main() {
#if !defined(CORE_ENGINE_SHARED)
  core_engine_visibility_macro_probe();
#endif
  return 0;
}
