#include "core/events/EventDispatcher.hpp"

#include <exception>
#include <utility>
#include <vector>

namespace core::events {

namespace {

class DispatchGuard {
 public:
  explicit DispatchGuard(bool& flag) noexcept : flag_{flag} { flag_ = true; }
  ~DispatchGuard() { flag_ = false; }

  DispatchGuard(const DispatchGuard&) = delete;
  DispatchGuard& operator=(const DispatchGuard&) = delete;

 private:
  bool& flag_;
};

} // namespace

EventDispatcher::EventDispatcher(EventRegistry& registry) noexcept : registry_{registry} {}

Result<EventResult> EventDispatcher::dispatch(const Event& event) {
  try {
    if (dispatching_) {
      return Result<EventResult>::fail(
          make_error(ErrorCode::InvalidState, "nested event dispatch is not allowed"));
    }
    if (!static_cast<bool>(event.id())) {
      return Result<EventResult>::fail(
          make_error(ErrorCode::ValidationFailed, "event id must not be zero"));
    }

    DispatchGuard guard{dispatching_};

    const auto handlers = registry_.handlers_for(event.type());
    std::size_t handled_count = 0;
    std::vector<Error> failures;

    for (const auto& handler : handlers) {
      try {
        auto outcome = handler->handle(event);
        if (outcome.has_value()) {
          ++handled_count;
        } else {
          failures.push_back(std::move(outcome.error()));
        }
      } catch (const std::exception& exception) {
        failures.push_back(
            make_error(ErrorCode::Internal, "event handler threw an exception", exception.what()));
      } catch (...) {
        failures.push_back(make_error(ErrorCode::Internal,
                                      "event handler threw an unknown exception"));
      }
    }

    return Result<EventResult>::ok(
        EventResult::make(event.id(), handled_count, std::move(failures)));
  } catch (const std::exception& exception) {
    return Result<EventResult>::fail(
        make_error(ErrorCode::Internal, "event dispatch failed", exception.what()));
  } catch (...) {
    return Result<EventResult>::fail(
        make_error(ErrorCode::Internal, "event dispatch failed"));
  }
}

} // namespace core::events
