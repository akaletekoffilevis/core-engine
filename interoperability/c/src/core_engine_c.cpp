#include "core_engine/core_engine.h"

#include "core/common/Clock.hpp"
#include "core/common/Identifier.hpp"
#include "core/configuration/EngineConfiguration.hpp"
#include "core/states/State.hpp"
#include "core/version.hpp"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <new>
#include <string>

namespace {

core_engine_status_t to_c_status(core::ErrorCode code) {
  using core::ErrorCode;
  switch (code) {
    case ErrorCode::None: return CORE_ENGINE_OK;
    case ErrorCode::InvalidArgument: return CORE_ENGINE_INVALID_ARGUMENT;
    case ErrorCode::NotFound: return CORE_ENGINE_NOT_FOUND;
    case ErrorCode::AlreadyExists: return CORE_ENGINE_ALREADY_EXISTS;
    case ErrorCode::InvalidState: return CORE_ENGINE_INVALID_STATE;
    case ErrorCode::InvalidTransition: return CORE_ENGINE_INVALID_TRANSITION;
    case ErrorCode::ResourceUnavailable: return CORE_ENGINE_RESOURCE_UNAVAILABLE;
    case ErrorCode::ValidationFailed: return CORE_ENGINE_VALIDATION_FAILED;
    case ErrorCode::ConfigurationError: return CORE_ENGINE_CONFIGURATION_ERROR;
    case ErrorCode::Cancelled: return CORE_ENGINE_CANCELLED;
    case ErrorCode::Timeout: return CORE_ENGINE_TIMEOUT;
    case ErrorCode::ExecutionFailed: return CORE_ENGINE_EXECUTION_FAILED;
    case ErrorCode::ConcurrencyError: return CORE_ENGINE_CONCURRENCY_ERROR;
    case ErrorCode::Internal: return CORE_ENGINE_INTERNAL;
  }
  return CORE_ENGINE_INTERNAL;
}

size_t copy_c_string(const char* src, char* buf, size_t buf_size) {
  const size_t len = (src == nullptr) ? 0 : std::strlen(src);
  if (buf != nullptr && buf_size > 0) {
    const size_t n = std::min(len, buf_size - 1);
    if (n > 0) {
      std::memcpy(buf, src, n);
    }
    buf[n] = '\0';
  }
  return len;
}

} // namespace

struct core_engine_ids {
  core::SequentialIdGenerator gen;
  explicit core_engine_ids(uint64_t start) : gen(start) {}
};

struct core_engine_manual_clock {
  core::ManualClock clock;
  explicit core_engine_manual_clock(int64_t start_ns)
      : clock(core::Timestamp{start_ns}) {}
};

struct core_engine_state_machine {
  core::states::StateMachine sm;
};

struct core_engine_config {
  core::EngineConfiguration cfg;
};

extern "C" {

uint32_t core_engine_abi_version(void) {
  return (uint32_t)CORE_ENGINE_C_ABI_VERSION;
}

uint32_t core_engine_version_major(void) {
  return (uint32_t)CORE_ENGINE_VERSION_MAJOR;
}

uint32_t core_engine_version_minor(void) {
  return (uint32_t)CORE_ENGINE_VERSION_MINOR;
}

uint32_t core_engine_version_patch(void) {
  return (uint32_t)CORE_ENGINE_VERSION_PATCH;
}

const char* core_engine_version_string(void) {
  return CORE_ENGINE_VERSION_STRING;
}

const char* core_engine_status_name(core_engine_status_t status) {
  switch (status) {
    case CORE_ENGINE_OK: return "ok";
    case CORE_ENGINE_INVALID_ARGUMENT: return "invalid_argument";
    case CORE_ENGINE_NOT_FOUND: return "not_found";
    case CORE_ENGINE_ALREADY_EXISTS: return "already_exists";
    case CORE_ENGINE_INVALID_STATE: return "invalid_state";
    case CORE_ENGINE_INVALID_TRANSITION: return "invalid_transition";
    case CORE_ENGINE_RESOURCE_UNAVAILABLE: return "resource_unavailable";
    case CORE_ENGINE_VALIDATION_FAILED: return "validation_failed";
    case CORE_ENGINE_CONFIGURATION_ERROR: return "configuration_error";
    case CORE_ENGINE_CANCELLED: return "cancelled";
    case CORE_ENGINE_TIMEOUT: return "timeout";
    case CORE_ENGINE_EXECUTION_FAILED: return "execution_failed";
    case CORE_ENGINE_CONCURRENCY_ERROR: return "concurrency_error";
    case CORE_ENGINE_INTERNAL: return "internal";
  }
  return "unknown";
}

size_t core_engine_status_message_copy(core_engine_status_t status, char* buf, size_t buf_size) {
  return copy_c_string(core_engine_status_name(status), buf, buf_size);
}

core_engine_ids_t* core_engine_ids_create(uint64_t start) {
  try {
    return new core_engine_ids(start);
  } catch (...) {
    return nullptr;
  }
}

void core_engine_ids_destroy(core_engine_ids_t* ids) {
  delete ids;
}

core_engine_status_t core_engine_ids_next(core_engine_ids_t* ids, uint64_t* out_value) {
  if (ids == nullptr || out_value == nullptr) {
    return CORE_ENGINE_INVALID_ARGUMENT;
  }
  try {
    const auto v = ids->gen.next();
    if (v == 0) {
      return CORE_ENGINE_INTERNAL;
    }
    *out_value = v;
    return CORE_ENGINE_OK;
  } catch (...) {
    return CORE_ENGINE_INTERNAL;
  }
}

core_engine_manual_clock_t* core_engine_manual_clock_create(int64_t start_ns) {
  try {
    return new core_engine_manual_clock(start_ns);
  } catch (...) {
    return nullptr;
  }
}

void core_engine_manual_clock_destroy(core_engine_manual_clock_t* clock) {
  delete clock;
}

int64_t core_engine_manual_clock_now_ns(core_engine_manual_clock_t* clock) {
  if (clock == nullptr) {
    return 0;
  }
  return clock->clock.now().count();
}

core_engine_status_t core_engine_manual_clock_advance_ns(core_engine_manual_clock_t* clock,
                                                         int64_t delta_ns) {
  if (clock == nullptr) {
    return CORE_ENGINE_INVALID_ARGUMENT;
  }
  try {
    clock->clock.advance(core::Timestamp{delta_ns});
    return CORE_ENGINE_OK;
  } catch (...) {
    return CORE_ENGINE_INTERNAL;
  }
}

core_engine_status_t core_engine_manual_clock_set_ns(core_engine_manual_clock_t* clock,
                                                     int64_t value_ns) {
  if (clock == nullptr) {
    return CORE_ENGINE_INVALID_ARGUMENT;
  }
  try {
    clock->clock.set(core::Timestamp{value_ns});
    return CORE_ENGINE_OK;
  } catch (...) {
    return CORE_ENGINE_INTERNAL;
  }
}

core_engine_state_machine_t* core_engine_state_machine_create(void) {
  try {
    return new core_engine_state_machine();
  } catch (...) {
    return nullptr;
  }
}

void core_engine_state_machine_destroy(core_engine_state_machine_t* sm) {
  delete sm;
}

core_engine_status_t core_engine_state_machine_add_state(core_engine_state_machine_t* sm,
                                                         uint64_t state_id,
                                                         const char* name) {
  if (sm == nullptr || name == nullptr) {
    return CORE_ENGINE_INVALID_ARGUMENT;
  }
  try {
    core::StateId id{state_id};
    auto r = sm->sm.add_state(id, std::string{name});
    if (!r.has_value()) {
      return to_c_status(r.error().code);
    }
    return CORE_ENGINE_OK;
  } catch (...) {
    return CORE_ENGINE_INTERNAL;
  }
}

core_engine_status_t core_engine_state_machine_set_initial(core_engine_state_machine_t* sm,
                                                           uint64_t state_id) {
  if (sm == nullptr) {
    return CORE_ENGINE_INVALID_ARGUMENT;
  }
  try {
    auto r = sm->sm.set_initial(core::StateId{state_id});
    if (!r.has_value()) {
      return to_c_status(r.error().code);
    }
    return CORE_ENGINE_OK;
  } catch (...) {
    return CORE_ENGINE_INTERNAL;
  }
}

core_engine_status_t core_engine_state_machine_add_transition(core_engine_state_machine_t* sm,
                                                              uint64_t from_state_id,
                                                              uint64_t to_state_id) {
  if (sm == nullptr) {
    return CORE_ENGINE_INVALID_ARGUMENT;
  }
  try {
    auto r = sm->sm.add_transition(core::StateId{from_state_id}, core::StateId{to_state_id}, nullptr);
    if (!r.has_value()) {
      return to_c_status(r.error().code);
    }
    return CORE_ENGINE_OK;
  } catch (...) {
    return CORE_ENGINE_INTERNAL;
  }
}

core_engine_status_t core_engine_state_machine_transition(core_engine_state_machine_t* sm,
                                                          uint64_t to_state_id) {
  if (sm == nullptr) {
    return CORE_ENGINE_INVALID_ARGUMENT;
  }
  try {
    auto r = sm->sm.transition(core::StateId{to_state_id});
    if (!r.has_value()) {
      return to_c_status(r.error().code);
    }
    return CORE_ENGINE_OK;
  } catch (...) {
    return CORE_ENGINE_INTERNAL;
  }
}

core_engine_status_t core_engine_state_machine_current(const core_engine_state_machine_t* sm,
                                                       uint64_t* out_state_id) {
  if (sm == nullptr || out_state_id == nullptr) {
    return CORE_ENGINE_INVALID_ARGUMENT;
  }
  try {
    auto r = sm->sm.current();
    if (!r.has_value()) {
      return to_c_status(r.error().code);
    }
    *out_state_id = r.value().value;
    return CORE_ENGINE_OK;
  } catch (...) {
    return CORE_ENGINE_INTERNAL;
  }
}

core_engine_status_t core_engine_state_machine_reset(core_engine_state_machine_t* sm) {
  if (sm == nullptr) {
    return CORE_ENGINE_INVALID_ARGUMENT;
  }
  try {
    auto r = sm->sm.reset();
    if (!r.has_value()) {
      return to_c_status(r.error().code);
    }
    return CORE_ENGINE_OK;
  } catch (...) {
    return CORE_ENGINE_INTERNAL;
  }
}

core_engine_config_t* core_engine_config_create(void) {
  try {
    return new core_engine_config();
  } catch (...) {
    return nullptr;
  }
}

void core_engine_config_destroy(core_engine_config_t* config) {
  delete config;
}

core_engine_status_t core_engine_config_set_execution_mode(core_engine_config_t* config,
                                                           core_engine_execution_mode_t mode) {
  if (config == nullptr) return CORE_ENGINE_INVALID_ARGUMENT;
  switch (mode) {
    case CORE_ENGINE_EXEC_SYNC:
      config->cfg.execution_mode = core::ExecutionMode::Synchronous;
      return CORE_ENGINE_OK;
    case CORE_ENGINE_EXEC_ASYNC:
      config->cfg.execution_mode = core::ExecutionMode::Asynchronous;
      return CORE_ENGINE_OK;
  }
  return CORE_ENGINE_INVALID_ARGUMENT;
}

core_engine_status_t core_engine_config_set_worker_count(core_engine_config_t* config,
                                                         uint32_t worker_count) {
  if (config == nullptr) return CORE_ENGINE_INVALID_ARGUMENT;
  config->cfg.worker_count = worker_count;
  return CORE_ENGINE_OK;
}

core_engine_status_t core_engine_config_set_max_queue_capacity(core_engine_config_t* config,
                                                               size_t capacity) {
  if (config == nullptr) return CORE_ENGINE_INVALID_ARGUMENT;
  config->cfg.max_queue_capacity = capacity;
  return CORE_ENGINE_OK;
}

core_engine_status_t core_engine_config_set_max_execution_time_ms(core_engine_config_t* config,
                                                                  int64_t ms) {
  if (config == nullptr) return CORE_ENGINE_INVALID_ARGUMENT;
  config->cfg.max_execution_time = std::chrono::milliseconds{ms};
  return CORE_ENGINE_OK;
}

core_engine_status_t core_engine_config_set_log_level(core_engine_config_t* config,
                                                      core_engine_log_level_t level) {
  if (config == nullptr) return CORE_ENGINE_INVALID_ARGUMENT;
  switch (level) {
    case CORE_ENGINE_LOG_OFF: config->cfg.log_level = core::LogLevel::Off; return CORE_ENGINE_OK;
    case CORE_ENGINE_LOG_ERROR: config->cfg.log_level = core::LogLevel::Error; return CORE_ENGINE_OK;
    case CORE_ENGINE_LOG_WARNING: config->cfg.log_level = core::LogLevel::Warning; return CORE_ENGINE_OK;
    case CORE_ENGINE_LOG_INFO: config->cfg.log_level = core::LogLevel::Info; return CORE_ENGINE_OK;
    case CORE_ENGINE_LOG_DEBUG: config->cfg.log_level = core::LogLevel::Debug; return CORE_ENGINE_OK;
    case CORE_ENGINE_LOG_TRACE: config->cfg.log_level = core::LogLevel::Trace; return CORE_ENGINE_OK;
  }
  return CORE_ENGINE_INVALID_ARGUMENT;
}

core_engine_status_t core_engine_config_set_metrics_enabled(core_engine_config_t* config,
                                                            int enabled) {
  if (config == nullptr) return CORE_ENGINE_INVALID_ARGUMENT;
  config->cfg.metrics_enabled = (enabled != 0);
  return CORE_ENGINE_OK;
}

core_engine_status_t core_engine_config_validate(const core_engine_config_t* config) {
  if (config == nullptr) return CORE_ENGINE_INVALID_ARGUMENT;
  auto r = core::validate(config->cfg);
  if (!r.has_value()) {
    return to_c_status(r.error().code);
  }
  return CORE_ENGINE_OK;
}

core_engine_status_t core_engine_log_level_parse(const char* text,
                                                 core_engine_log_level_t* out_level) {
  if (text == nullptr || out_level == nullptr) return CORE_ENGINE_INVALID_ARGUMENT;
  core::LogLevel lvl{};
  auto r = core::parse_log_level(text, lvl);
  if (!r.has_value()) {
    return to_c_status(r.error().code);
  }
  switch (lvl) {
    case core::LogLevel::Off: *out_level = CORE_ENGINE_LOG_OFF; return CORE_ENGINE_OK;
    case core::LogLevel::Error: *out_level = CORE_ENGINE_LOG_ERROR; return CORE_ENGINE_OK;
    case core::LogLevel::Warning: *out_level = CORE_ENGINE_LOG_WARNING; return CORE_ENGINE_OK;
    case core::LogLevel::Info: *out_level = CORE_ENGINE_LOG_INFO; return CORE_ENGINE_OK;
    case core::LogLevel::Debug: *out_level = CORE_ENGINE_LOG_DEBUG; return CORE_ENGINE_OK;
    case core::LogLevel::Trace: *out_level = CORE_ENGINE_LOG_TRACE; return CORE_ENGINE_OK;
  }
  return CORE_ENGINE_INTERNAL;
}

size_t core_engine_format_timestamp_ns(int64_t ns, char* buf, size_t buf_size) {
  try {
    const auto s = core::format_timestamp(core::Timestamp{ns});
    return copy_c_string(s.c_str(), buf, buf_size);
  } catch (...) {
    return copy_c_string("0", buf, buf_size);
  }
}

} // extern "C"