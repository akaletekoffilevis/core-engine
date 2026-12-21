#include "core/version.hpp"

#include <iostream>
#include <string>

int main() {
  using namespace core;
  static_assert(CORE_ENGINE_VERSION_MAJOR == 0);
  static_assert(CORE_ENGINE_VERSION_MINOR == 1);
  static_assert(CORE_ENGINE_VERSION_PATCH == 0);
#if CORE_ENGINE_HAS_PUBLIC_API != 1
  std::cerr << "CHECK failed: CORE_ENGINE_HAS_PUBLIC_API != 1\n";
  return 1;
#endif
  const auto v = version();
  auto fail = [&](const char* expr) {
    std::cerr << "CHECK failed: " << expr << "\n";
    return 1;
  };
  if (!(v.major == CORE_ENGINE_VERSION_MAJOR)) return fail("v.major == CORE_ENGINE_VERSION_MAJOR");
  if (!(v.minor == CORE_ENGINE_VERSION_MINOR)) return fail("v.minor == CORE_ENGINE_VERSION_MINOR");
  if (!(v.patch == CORE_ENGINE_VERSION_PATCH)) return fail("v.patch == CORE_ENGINE_VERSION_PATCH");
  if (!(std::string{CORE_ENGINE_VERSION_STRING} == "0.1.0")) return fail("version string == 0.1.0");
  return 0;
}
