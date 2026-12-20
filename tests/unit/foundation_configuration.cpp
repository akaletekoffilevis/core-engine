#include "core/configuration/EngineConfiguration.hpp"

#include <cassert>
#include <chrono>
#include <string>

int main() {
  using namespace core;

  const EngineConfiguration valid{};
  auto ok = validate(valid);
  assert(ok.has_value());
  assert(ok.value().worker_count == 1);
  assert(ok.value().max_queue_capacity == 1024);
  assert(ok.value().log_level == LogLevel::Info);
  assert(ok.value().metrics_enabled);

  auto zero_workers = valid;
  zero_workers.worker_count = 0;
  auto r1 = validate(zero_workers);
  assert(!r1.has_value());
  assert(r1.error().code == ErrorCode::ConfigurationError);

  auto zero_capacity = valid;
  zero_capacity.max_queue_capacity = 0;
  auto r2 = validate(zero_capacity);
  assert(!r2.has_value());
  assert(r2.error().code == ErrorCode::ConfigurationError);

  auto negative_timeout = valid;
  negative_timeout.max_execution_time = std::chrono::milliseconds{-1};
  auto r3 = validate(negative_timeout);
  assert(!r3.has_value());
  assert(r3.error().code == ErrorCode::ConfigurationError);

  auto sync_multi = valid;
  sync_multi.execution_mode = ExecutionMode::Synchronous;
  sync_multi.worker_count = 4;
  auto r4 = validate(sync_multi);
  assert(!r4.has_value());
  assert(r4.error().code == ErrorCode::ConfigurationError);
  assert(r4.error().detail == "synchronous mode requires exactly one worker");

  auto async_multi = valid;
  async_multi.execution_mode = ExecutionMode::Asynchronous;
  async_multi.worker_count = 4;
  assert(validate(async_multi).has_value());

  LogLevel level = LogLevel::Off;
  auto p1 = parse_log_level("WaRnInG", level);
  assert(p1.has_value());
  assert(level == LogLevel::Warning);
  assert(to_string(level) == "warning");

  auto p2 = parse_log_level("nope", level);
  assert(!p2.has_value());
  assert(p2.error().code == ErrorCode::ConfigurationError);
}
