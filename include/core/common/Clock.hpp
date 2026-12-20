#pragma once

#include <chrono>
#include <string>

namespace core {

using Timestamp = std::chrono::nanoseconds;

class IClock {
 public:
  virtual ~IClock() = default;
  [[nodiscard]] virtual Timestamp now() = 0;
};

class SystemClock final : public IClock {
 public:
  [[nodiscard]] Timestamp now() override;
};

class ManualClock final : public IClock {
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
[[nodiscard]] std::string format_timestamp(Timestamp value);

} // namespace core
