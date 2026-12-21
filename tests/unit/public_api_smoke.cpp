#include "core/core.hpp"

#include <cassert>
#include <string>

int main() {
  using namespace core;

  // version macros match runtime
  static_assert(CORE_ENGINE_VERSION_MAJOR == 0);
  static_assert(CORE_ENGINE_VERSION_MINOR == 1);
  static_assert(CORE_ENGINE_VERSION_PATCH == 0);
  const auto v = version();
  assert(v.major == CORE_ENGINE_VERSION_MAJOR);
  assert(v.minor == CORE_ENGINE_VERSION_MINOR);
  assert(v.patch == CORE_ENGINE_VERSION_PATCH);
  assert(std::string{CORE_ENGINE_VERSION_STRING} == "0.1.0");

  // visibility macro is defined (expands to nothing in a static build)
#if !defined(CORE_ENGINE_API)
#error "CORE_ENGINE_API must be defined"
#endif

  // exercise a few public types to ensure headers compile
  Error e = make_error(ErrorCode::None, "ok");
  (void)e;
  ManualClock clock;
  (void)clock;
  Metadata m;
  (void)m;

  return 0;
}
