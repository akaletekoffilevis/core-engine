#pragma once

#include "core/common/Error.hpp"
#include "core/common/Result.hpp"
#include "core/version.hpp"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace core {

enum class ExecutionMode { Synchronous, Asynchronous };

enum class LogLevel { Off, Error, Warning, Info, Debug, Trace };

struct EngineConfiguration {
  ExecutionMode execution_mode{ExecutionMode::Synchronous};
  std::uint32_t worker_count{1};
  std::size_t max_queue_capacity{1024};
  std::chrono::milliseconds max_execution_time{0};
  LogLevel log_level{LogLevel::Info};
  bool metrics_enabled{true};
};

[[nodiscard]] CORE_ENGINE_API Result<EngineConfiguration> validate(const EngineConfiguration& config);

[[nodiscard]] CORE_ENGINE_API VoidResult parse_log_level(std::string_view text, LogLevel& out);

[[nodiscard]] CORE_ENGINE_API std::string_view to_string(LogLevel level) noexcept;

} // namespace core
