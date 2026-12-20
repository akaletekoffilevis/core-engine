#include "core/common/Clock.hpp"

namespace core {

Timestamp SystemClock::now() {
  return std::chrono::duration_cast<Timestamp>(
      std::chrono::steady_clock::now().time_since_epoch());
}

ManualClock::ManualClock(Timestamp start) noexcept : current_{start} {}

Timestamp ManualClock::now() {
  return current_;
}

void ManualClock::advance(Timestamp delta) noexcept {
  if (delta <= Timestamp{0}) {
    return;
  }
  current_ += delta;
}

void ManualClock::set(Timestamp value) noexcept {
  if (value > current_) {
    current_ = value;
  }
}

std::string format_timestamp(Timestamp value) {
  return std::to_string(value.count());
}

} // namespace core
