/* Stable C ABI facade for CORE ENGINE (0.2.0, ABI 1).
 * Public C contract: no C++ types cross this boundary.
 * ABI is versioned by CORE_ENGINE_C_ABI_VERSION; additive changes only within a major ABI.
 */
#ifndef CORE_ENGINE_H
#define CORE_ENGINE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32) || defined(__CYGWIN__)
#  if defined(CORE_ENGINE_C_SHARED)
#    if defined(CORE_ENGINE_C_BUILDING)
#      define CORE_ENGINE_C_API __declspec(dllexport)
#    else
#      define CORE_ENGINE_C_API __declspec(dllimport)
#    endif
#  else
#    define CORE_ENGINE_C_API
#  endif
#else
#  if defined(CORE_ENGINE_C_SHARED)
#    define CORE_ENGINE_C_API __attribute__((visibility("default")))
#  else
#    define CORE_ENGINE_C_API
#  endif
#endif

/* ABI version for the C facade (independent from the library semver). */
#define CORE_ENGINE_C_ABI_VERSION 1u

typedef enum core_engine_status {
  CORE_ENGINE_OK = 0,
  CORE_ENGINE_INVALID_ARGUMENT = 1,
  CORE_ENGINE_NOT_FOUND = 2,
  CORE_ENGINE_ALREADY_EXISTS = 3,
  CORE_ENGINE_INVALID_STATE = 4,
  CORE_ENGINE_INVALID_TRANSITION = 5,
  CORE_ENGINE_RESOURCE_UNAVAILABLE = 6,
  CORE_ENGINE_VALIDATION_FAILED = 7,
  CORE_ENGINE_CONFIGURATION_ERROR = 8,
  CORE_ENGINE_CANCELLED = 9,
  CORE_ENGINE_TIMEOUT = 10,
  CORE_ENGINE_EXECUTION_FAILED = 11,
  CORE_ENGINE_CONCURRENCY_ERROR = 12,
  CORE_ENGINE_INTERNAL = 13
} core_engine_status_t;

typedef enum core_engine_execution_mode {
  CORE_ENGINE_EXEC_SYNC = 0,
  CORE_ENGINE_EXEC_ASYNC = 1
} core_engine_execution_mode_t;

typedef enum core_engine_log_level {
  CORE_ENGINE_LOG_OFF = 0,
  CORE_ENGINE_LOG_ERROR = 1,
  CORE_ENGINE_LOG_WARNING = 2,
  CORE_ENGINE_LOG_INFO = 3,
  CORE_ENGINE_LOG_DEBUG = 4,
  CORE_ENGINE_LOG_TRACE = 5
} core_engine_log_level_t;

typedef struct core_engine_ids core_engine_ids_t;
typedef struct core_engine_manual_clock core_engine_manual_clock_t;
typedef struct core_engine_state_machine core_engine_state_machine_t;
typedef struct core_engine_config core_engine_config_t;

/* Version / ABI */
CORE_ENGINE_C_API uint32_t core_engine_abi_version(void);
CORE_ENGINE_C_API uint32_t core_engine_version_major(void);
CORE_ENGINE_C_API uint32_t core_engine_version_minor(void);
CORE_ENGINE_C_API uint32_t core_engine_version_patch(void);
CORE_ENGINE_C_API const char* core_engine_version_string(void);

/* Status helpers */
CORE_ENGINE_C_API const char* core_engine_status_name(core_engine_status_t status);
/* Copies a human-readable message for status into buf (NUL-terminated when buf_size>0).
 * Returns the number of bytes that would be written excluding the NUL (like snprintf). */
CORE_ENGINE_C_API size_t core_engine_status_message_copy(core_engine_status_t status,
                                                         char* buf,
                                                         size_t buf_size);

/* ID generator (sequential). */
CORE_ENGINE_C_API core_engine_ids_t* core_engine_ids_create(uint64_t start);
CORE_ENGINE_C_API void core_engine_ids_destroy(core_engine_ids_t* ids);
CORE_ENGINE_C_API core_engine_status_t core_engine_ids_next(core_engine_ids_t* ids,
                                                            uint64_t* out_value);

/* Manual clock (deterministic). Timestamps are nanoseconds. */
CORE_ENGINE_C_API core_engine_manual_clock_t* core_engine_manual_clock_create(int64_t start_ns);
CORE_ENGINE_C_API void core_engine_manual_clock_destroy(core_engine_manual_clock_t* clock);
CORE_ENGINE_C_API int64_t core_engine_manual_clock_now_ns(core_engine_manual_clock_t* clock);
CORE_ENGINE_C_API core_engine_status_t core_engine_manual_clock_advance_ns(
    core_engine_manual_clock_t* clock, int64_t delta_ns);
CORE_ENGINE_C_API core_engine_status_t core_engine_manual_clock_set_ns(
    core_engine_manual_clock_t* clock, int64_t value_ns);

/* State machine (uint64 state ids, NUL-terminated names). No guards/actions across C ABI. */
CORE_ENGINE_C_API core_engine_state_machine_t* core_engine_state_machine_create(void);
CORE_ENGINE_C_API void core_engine_state_machine_destroy(core_engine_state_machine_t* sm);
CORE_ENGINE_C_API core_engine_status_t core_engine_state_machine_add_state(
    core_engine_state_machine_t* sm, uint64_t state_id, const char* name);
CORE_ENGINE_C_API core_engine_status_t core_engine_state_machine_set_initial(
    core_engine_state_machine_t* sm, uint64_t state_id);
CORE_ENGINE_C_API core_engine_status_t core_engine_state_machine_add_transition(
    core_engine_state_machine_t* sm, uint64_t from_state_id, uint64_t to_state_id);
CORE_ENGINE_C_API core_engine_status_t core_engine_state_machine_transition(
    core_engine_state_machine_t* sm, uint64_t to_state_id);
CORE_ENGINE_C_API core_engine_status_t core_engine_state_machine_current(
    const core_engine_state_machine_t* sm, uint64_t* out_state_id);
CORE_ENGINE_C_API core_engine_status_t core_engine_state_machine_reset(
    core_engine_state_machine_t* sm);

/* Engine configuration (validated via core::validate). */
CORE_ENGINE_C_API core_engine_config_t* core_engine_config_create(void);
CORE_ENGINE_C_API void core_engine_config_destroy(core_engine_config_t* config);
CORE_ENGINE_C_API core_engine_status_t core_engine_config_set_execution_mode(
    core_engine_config_t* config, core_engine_execution_mode_t mode);
CORE_ENGINE_C_API core_engine_status_t core_engine_config_set_worker_count(
    core_engine_config_t* config, uint32_t worker_count);
CORE_ENGINE_C_API core_engine_status_t core_engine_config_set_max_queue_capacity(
    core_engine_config_t* config, size_t capacity);
CORE_ENGINE_C_API core_engine_status_t core_engine_config_set_max_execution_time_ms(
    core_engine_config_t* config, int64_t ms);
CORE_ENGINE_C_API core_engine_status_t core_engine_config_set_log_level(
    core_engine_config_t* config, core_engine_log_level_t level);
CORE_ENGINE_C_API core_engine_status_t core_engine_config_set_metrics_enabled(
    core_engine_config_t* config, int enabled);
CORE_ENGINE_C_API core_engine_status_t core_engine_config_validate(
    const core_engine_config_t* config);

/* Log level parse (case-insensitive). */
CORE_ENGINE_C_API core_engine_status_t core_engine_log_level_parse(
    const char* text, core_engine_log_level_t* out_level);

/* Timestamp formatting (decimal nanoseconds). Returns chars written excluding NUL (like snprintf). */
CORE_ENGINE_C_API size_t core_engine_format_timestamp_ns(int64_t ns, char* buf, size_t buf_size);

#ifdef __cplusplus
}
#endif

#endif /* CORE_ENGINE_H */