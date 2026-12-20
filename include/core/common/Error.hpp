#pragma once

#include <string>
#include <string_view>
#include <utility>

namespace core {

enum class ErrorCode : int {
  None = 0,
  InvalidArgument,
  NotFound,
  AlreadyExists,
  InvalidState,
  InvalidTransition,
  ResourceUnavailable,
  ValidationFailed,
  ConfigurationError,
  Cancelled,
  Timeout,
  ExecutionFailed,
  ConcurrencyError,
  Internal
};

struct Error {
  ErrorCode code{ErrorCode::None};
  std::string message;
  std::string detail;
};

[[nodiscard]] constexpr bool is_error(ErrorCode code) noexcept {
  return code != ErrorCode::None;
}

[[nodiscard]] inline Error make_error(ErrorCode code,
                                      std::string message,
                                      std::string detail = {}) {
  return Error{code, std::move(message), std::move(detail)};
}

[[nodiscard]] inline std::string_view to_string(ErrorCode code) noexcept {
  switch (code) {
    case ErrorCode::None: return "none";
    case ErrorCode::InvalidArgument: return "invalid_argument";
    case ErrorCode::NotFound: return "not_found";
    case ErrorCode::AlreadyExists: return "already_exists";
    case ErrorCode::InvalidState: return "invalid_state";
    case ErrorCode::InvalidTransition: return "invalid_transition";
    case ErrorCode::ResourceUnavailable: return "resource_unavailable";
    case ErrorCode::ValidationFailed: return "validation_failed";
    case ErrorCode::ConfigurationError: return "configuration_error";
    case ErrorCode::Cancelled: return "cancelled";
    case ErrorCode::Timeout: return "timeout";
    case ErrorCode::ExecutionFailed: return "execution_failed";
    case ErrorCode::ConcurrencyError: return "concurrency_error";
    case ErrorCode::Internal: return "internal";
  }
  return "unknown";
}

} // namespace core
