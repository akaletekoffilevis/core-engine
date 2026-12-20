#include "core/events/EventBus.hpp"

#include <algorithm>
#include <utility>
#include <vector>

namespace core::events {

namespace {

class BusyGuard {
 public:
  explicit BusyGuard(bool& flag) noexcept : flag_{flag} { flag_ = true; }
  ~BusyGuard() { flag_ = false; }

  BusyGuard(const BusyGuard&) = delete;
  BusyGuard& operator=(const BusyGuard&) = delete;

 private:
  bool& flag_;
};

} // namespace

EventBus::EventBus(IClock& clock, IIdGenerator& ids)
    : clock_{clock}, ids_{ids}, dispatcher_{registry_} {}

VoidResult EventBus::enqueue(Event event) {
  if (!static_cast<bool>(event.id())) {
    return VoidResult::fail(
        make_error(ErrorCode::ValidationFailed, "event id must not be zero"));
  }
  if (event.type().value().empty()) {
    return VoidResult::fail(
        make_error(ErrorCode::ValidationFailed, "event type must not be empty"));
  }

  const auto duplicate = std::any_of(
      pending_.begin(), pending_.end(),
      [&](const Event& pending) { return pending.id() == event.id(); });
  if (duplicate) {
    return VoidResult::fail(
        make_error(ErrorCode::AlreadyExists, "event id is already pending"));
  }

  pending_.push_back(std::move(event));
  return VoidResult::ok({});
}

Result<EventResult> EventBus::dispatch_pending() {
  Event event = std::move(pending_.front());
  pending_.pop_front();
  return dispatcher_.dispatch(event);
}

Result<EventResult> EventBus::dispatch_one() {
  if (busy_) {
    return Result<EventResult>::fail(
        make_error(ErrorCode::InvalidState, "nested event dispatch is not allowed"));
  }
  if (pending_.empty()) {
    return Result<EventResult>::fail(make_error(ErrorCode::NotFound, "no pending event"));
  }

  BusyGuard guard{busy_};
  return dispatch_pending();
}

Result<std::vector<EventResult>> EventBus::flush() {
  if (busy_) {
    return Result<std::vector<EventResult>>::fail(
        make_error(ErrorCode::InvalidState, "nested event flush is not allowed"));
  }

  BusyGuard guard{busy_};
  std::vector<EventResult> results;
  const auto count = pending_.size();
  results.reserve(count);
  for (std::size_t i = 0; i < count; ++i) {
    auto result = dispatch_pending();
    if (!result.has_value()) {
      return Result<std::vector<EventResult>>::fail(result.error());
    }
    results.push_back(std::move(result.value()));
  }
  return Result<std::vector<EventResult>>::ok(std::move(results));
}

} // namespace core::events
