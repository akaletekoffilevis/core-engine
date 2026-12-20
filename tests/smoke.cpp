#include "core/core.hpp"

#include <iostream>

int main() {
  const auto v = core::version();
  std::cout << "core-engine " << v.major << "." << v.minor << "." << v.patch << "\n";
  return (v.major == 0 && v.minor == 1 && v.patch == 0) ? 0 : 1;
}
