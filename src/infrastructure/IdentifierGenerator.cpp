#include "core/common/Identifier.hpp"

#include <limits>

namespace core {

SequentialIdGenerator::SequentialIdGenerator(std::uint64_t start) noexcept
    : next_{start == 0 ? 1 : start} {}

std::uint64_t SequentialIdGenerator::next() {
  if (next_ == std::numeric_limits<std::uint64_t>::max()) {
    next_ = 0;
    return 0;
  }
  const auto value = next_;
  ++next_;
  return value;
}

} // namespace core
