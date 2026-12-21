#include "core/version.hpp"

int main() {
  // CORE_ENGINE_API must be defined
#if !defined(CORE_ENGINE_API)
#error "CORE_ENGINE_API must be defined"
#endif

  // Valid in both static (macro empty) and shared (macro expands to an
  // attribute/specifier) builds.
  CORE_ENGINE_API int marker = 0;
  (void)marker;

  // CORE_ENGINE_DEPRECATED must be defined
#if !defined(CORE_ENGINE_DEPRECATED)
#error "CORE_ENGINE_DEPRECATED must be defined"
#endif

  return 0;
}
