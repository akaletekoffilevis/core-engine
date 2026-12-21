#include "core/core.hpp"

#include <iostream>
#include <string>

int main() {
  using namespace core;

  // version macros match runtime
  static_assert(CORE_ENGINE_VERSION_MAJOR == 0);
  static_assert(CORE_ENGINE_VERSION_MINOR == 1);
  static_assert(CORE_ENGINE_VERSION_PATCH == 0);
  const auto v = version();
  auto fail = [&](const char* expr) {
    std::cerr << "CHECK failed: " << expr << "\n";
    return 1;
  };
  if (!(v.major == CORE_ENGINE_VERSION_MAJOR)) return fail("v.major == CORE_ENGINE_VERSION_MAJOR");
  if (!(v.minor == CORE_ENGINE_VERSION_MINOR)) return fail("v.minor == CORE_ENGINE_VERSION_MINOR");
  if (!(v.patch == CORE_ENGINE_VERSION_PATCH)) return fail("v.patch == CORE_ENGINE_VERSION_PATCH");
  if (!(std::string{CORE_ENGINE_VERSION_STRING} == "0.1.0")) return fail("version string == 0.1.0");

  // visibility macro is defined (expands to nothing in a static build)
#if !defined(CORE_ENGINE_API)
#error "CORE_ENGINE_API must be defined"
#endif

  // exercise a few public types to ensure headers compile
  Error e = make_error(ErrorCode::None, "ok");
  if (is_error(e.code)) return fail("ok error should not be an error");
  ManualClock clock;
  (void)clock;
  Metadata m;
  (void)m;

  return 0;
}
