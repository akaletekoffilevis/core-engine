#include "core/version.hpp"

#include <cassert>
#include <string>

int main() {
  using namespace core;
  static_assert(CORE_ENGINE_VERSION_MAJOR == 0);
  static_assert(CORE_ENGINE_VERSION_MINOR == 1);
  static_assert(CORE_ENGINE_VERSION_PATCH == 0);
  const auto v = version();
  assert(v.major == CORE_ENGINE_VERSION_MAJOR);
  assert(v.minor == CORE_ENGINE_VERSION_MINOR);
  assert(v.patch == CORE_ENGINE_VERSION_PATCH);
  assert(std::string{CORE_ENGINE_VERSION_STRING} == "0.1.0");
  return 0;
}
