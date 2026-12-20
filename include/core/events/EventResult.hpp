#pragma once

#include "core/common/Error.hpp"
#include "core/common/Identifier.hpp"

#include <cstddef>
#include <utility>
#include <vector>

namespace core::events {

enum class HandlerStatus { Handled, Failed };

class EventResult {
 public:
  [[nodiscard]] static EventResult make(EventId id, std::size_t handled_count,
                                        std::vector<Error> failures = {}) {
    return EventResult{id, handled_count, std::move(failures)};
  }

  [[nodiscard]] EventId event_id() const noexcept { return id_; }
  [[nodiscard]] std::size_t handled_count() const noexcept { return handled_count_; }
  [[nodiscard]] std::size_t failed_count() const noexcept { return failures_.size(); }
  [[nodiscard]] const std::vector<Error>& failures() const noexcept { return failures_; }
  [[nodiscard]] bool ok() const noexcept { return failures_.empty(); }

 private:
  EventResult(EventId id, std::size_t handled_count, std::vector<Error> failures)
      : id_{id}, handled_count_{handled_count}, failures_{std::move(failures)} {}

  EventId id_;
  std::size_t handled_count_;
  std::vector<Error> failures_;
};

} // namespace core::events
