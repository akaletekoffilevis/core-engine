#pragma once

#include "core/version.hpp"

#include <chrono>
#include <string>

namespace core {

using Timestamp = std::chrono::nanoseconds;

class CORE_ENGINE_API IClock {
 public:
  virtual ~IClock() = default;
  [[nodiscard]] virtual Timestamp now() = 0;
};

class CORE_ENGINE_API SystemClock final : public IClock {
 public:
  [[nodiscard]] Timestamp now() override;
};

class CORE_ENGINE_API ManualClock final : public IClock {
 public:
  explicit ManualClock(Timestamp start = Timestamp{0}) noexcept;

  [[nodiscard]] Timestamp now() override;
  void advance(Timestamp delta) noexcept;
  void set(Timestamp value) noexcept;

 private:
  Timestamp current_;
};

// The core stays portable: timestamps are formatted as decimal nanoseconds,
// not as calendar time. No time-zone database is needed.
[[nodiscard]] CORE_ENGINE_API std::string format_timestamp(Timestamp value);

} // namespace core
