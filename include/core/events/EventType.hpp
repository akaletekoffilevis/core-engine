#pragma once

#include "core/common/Error.hpp"
#include "core/common/Result.hpp"

#include <cstddef>
#include <functional>
#include <string>
#include <string_view>
#include <utility>

namespace core::events {

class EventType {
 public:
  [[nodiscard]] static Result<EventType> make(std::string value) {
    if (value.empty()) {
      return Result<EventType>::fail(
          make_error(ErrorCode::ValidationFailed, "event type must not be empty"));
    }
    return Result<EventType>::ok(EventType{std::move(value)});
  }

  [[nodiscard]] std::string_view value() const noexcept { return value_; }

  friend bool operator==(const EventType&, const EventType&) noexcept = default;

  struct Hash {
    [[nodiscard]] std::size_t operator()(const EventType& type) const noexcept {
      return std::hash<std::string>{}(type.value_);
    }
  };

 private:
  explicit EventType(std::string value) : value_{std::move(value)} {}

  std::string value_;
};

} // namespace core::events
