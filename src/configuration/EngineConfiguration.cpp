#include "core/configuration/EngineConfiguration.hpp"

#include <algorithm>
#include <cctype>
#include <utility>

namespace core {
namespace {

bool iequals(std::string_view a, std::string_view b) {
  return a.size() == b.size() &&
         std::equal(a.begin(), a.end(), b.begin(), [](char lhs, char rhs) {
           return std::tolower(static_cast<unsigned char>(lhs)) ==
                  std::tolower(static_cast<unsigned char>(rhs));
         });
}

} // namespace

Result<EngineConfiguration> validate(const EngineConfiguration& config) {
  if (config.worker_count == 0) {
    return Result<EngineConfiguration>::fail(
        make_error(ErrorCode::ConfigurationError, "worker_count must be greater than zero"));
  }
  if (config.max_queue_capacity == 0) {
    return Result<EngineConfiguration>::fail(
        make_error(ErrorCode::ConfigurationError, "max_queue_capacity must be greater than zero"));
  }
  if (config.max_execution_time < std::chrono::milliseconds{0}) {
    return Result<EngineConfiguration>::fail(
        make_error(ErrorCode::ConfigurationError, "max_execution_time must not be negative"));
  }
  if (config.execution_mode == ExecutionMode::Synchronous && config.worker_count != 1) {
    return Result<EngineConfiguration>::fail(
        make_error(ErrorCode::ConfigurationError,
                   "synchronous mode requires exactly one worker",
                   "synchronous mode requires exactly one worker"));
  }
  return Result<EngineConfiguration>::ok(config);
}

VoidResult parse_log_level(std::string_view text, LogLevel& out) {
  if (iequals(text, "off")) { out = LogLevel::Off; return VoidResult::ok({}); }
  if (iequals(text, "error")) { out = LogLevel::Error; return VoidResult::ok({}); }
  if (iequals(text, "warning")) { out = LogLevel::Warning; return VoidResult::ok({}); }
  if (iequals(text, "info")) { out = LogLevel::Info; return VoidResult::ok({}); }
  if (iequals(text, "debug")) { out = LogLevel::Debug; return VoidResult::ok({}); }
  if (iequals(text, "trace")) { out = LogLevel::Trace; return VoidResult::ok({}); }
  return VoidResult::fail(
      make_error(ErrorCode::ConfigurationError, "unknown log level", std::string{text}));
}

std::string_view to_string(LogLevel level) noexcept {
  switch (level) {
    case LogLevel::Off: return "off";
    case LogLevel::Error: return "error";
    case LogLevel::Warning: return "warning";
    case LogLevel::Info: return "info";
    case LogLevel::Debug: return "debug";
    case LogLevel::Trace: return "trace";
  }
  return "unknown";
}

} // namespace core
