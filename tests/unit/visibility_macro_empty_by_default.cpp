#include "core/version.hpp"

int main() {
  // CORE_ENGINE_API must be defined
#if !defined(CORE_ENGINE_API)
#error "CORE_ENGINE_API must be defined"
#endif

  // In a static build it expands to nothing: this declaration must compile.
  int marker CORE_ENGINE_API = 0;
  (void)marker;

  // CORE_ENGINE_DEPRECATED must be defined
#if !defined(CORE_ENGINE_DEPRECATED)
#error "CORE_ENGINE_DEPRECATED must be defined"
#endif

  return 0;
}
