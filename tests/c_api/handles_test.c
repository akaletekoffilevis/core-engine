#include "core_engine/core_engine.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

static void test_ids(void) {
  core_engine_ids_t* ids = core_engine_ids_create(10);
  assert(ids != NULL);
  uint64_t v = 0;
  assert(core_engine_ids_next(ids, &v) == CORE_ENGINE_OK);
  assert(v == 10);
  assert(core_engine_ids_next(ids, &v) == CORE_ENGINE_OK);
  assert(v == 11);
  core_engine_ids_destroy(ids);
  core_engine_ids_destroy(NULL); /* no-op */
}

static void test_clock(void) {
  core_engine_manual_clock_t* c = core_engine_manual_clock_create(100);
  assert(c != NULL);
  assert(core_engine_manual_clock_now_ns(c) == 100);
  assert(core_engine_manual_clock_advance_ns(c, 50) == CORE_ENGINE_OK);
  assert(core_engine_manual_clock_now_ns(c) == 150);
  assert(core_engine_manual_clock_set_ns(c, 200) == CORE_ENGINE_OK);
  assert(core_engine_manual_clock_now_ns(c) == 200);
  /* set backwards is ignored (monotonic) */
  assert(core_engine_manual_clock_set_ns(c, 50) == CORE_ENGINE_OK);
  assert(core_engine_manual_clock_now_ns(c) == 200);
  core_engine_manual_clock_destroy(c);
}

static void test_state_machine(void) {
  core_engine_state_machine_t* sm = core_engine_state_machine_create();
  assert(sm != NULL);
  assert(core_engine_state_machine_add_state(sm, 1, "idle") == CORE_ENGINE_OK);
  assert(core_engine_state_machine_add_state(sm, 2, "running") == CORE_ENGINE_OK);
  assert(core_engine_state_machine_add_state(sm, 1, "dup") == CORE_ENGINE_ALREADY_EXISTS);
  assert(core_engine_state_machine_set_initial(sm, 1) == CORE_ENGINE_OK);
  assert(core_engine_state_machine_add_transition(sm, 1, 2) == CORE_ENGINE_OK);

  uint64_t cur = 0;
  assert(core_engine_state_machine_current(sm, &cur) == CORE_ENGINE_OK);
  assert(cur == 1);

  assert(core_engine_state_machine_transition(sm, 2) == CORE_ENGINE_OK);
  assert(core_engine_state_machine_current(sm, &cur) == CORE_ENGINE_OK);
  assert(cur == 2);

  /* invalid transition */
  assert(core_engine_state_machine_transition(sm, 1) == CORE_ENGINE_INVALID_TRANSITION);

  assert(core_engine_state_machine_reset(sm) == CORE_ENGINE_OK);
  assert(core_engine_state_machine_current(sm, &cur) == CORE_ENGINE_OK);
  assert(cur == 1);

  core_engine_state_machine_destroy(sm);
}

static void test_status_buffer(void) {
  const char* name = core_engine_status_name(CORE_ENGINE_INVALID_ARGUMENT);
  assert(name != NULL);
  assert(strcmp(name, "invalid_argument") == 0);
  char buf[8];
  size_t n = core_engine_status_message_copy(CORE_ENGINE_OK, buf, sizeof(buf));
  assert(n > 0);
  assert(strcmp(buf, "ok") == 0);
  /* small buffer still returns required size */
  char small[2];
  size_t n2 = core_engine_status_message_copy(CORE_ENGINE_NOT_FOUND, small, sizeof(small));
  assert(n2 > sizeof(small));
  assert(small[1] == '\0');
}

static void test_engine_config(void) {
  core_engine_config_t* cfg = core_engine_config_create();
  assert(cfg != NULL);
  assert(core_engine_config_set_execution_mode(cfg, CORE_ENGINE_EXEC_SYNC) == CORE_ENGINE_OK);
  assert(core_engine_config_set_worker_count(cfg, 1) == CORE_ENGINE_OK);
  assert(core_engine_config_set_max_queue_capacity(cfg, 1024) == CORE_ENGINE_OK);
  assert(core_engine_config_set_max_execution_time_ms(cfg, 0) == CORE_ENGINE_OK);
  assert(core_engine_config_set_log_level(cfg, CORE_ENGINE_LOG_INFO) == CORE_ENGINE_OK);
  assert(core_engine_config_set_metrics_enabled(cfg, 1) == CORE_ENGINE_OK);
  assert(core_engine_config_validate(cfg) == CORE_ENGINE_OK);

  /* invalid: zero workers */
  assert(core_engine_config_set_worker_count(cfg, 0) == CORE_ENGINE_OK);
  assert(core_engine_config_validate(cfg) == CORE_ENGINE_CONFIGURATION_ERROR);

  /* invalid execution mode value */
  assert(core_engine_config_set_execution_mode(cfg, 99) == CORE_ENGINE_INVALID_ARGUMENT);

  core_engine_config_destroy(cfg);

  /* parse log level */
  core_engine_log_level_t lvl = CORE_ENGINE_LOG_OFF;
  assert(core_engine_log_level_parse("debug", &lvl) == CORE_ENGINE_OK);
  assert(lvl == CORE_ENGINE_LOG_DEBUG);
  assert(core_engine_log_level_parse("nope", &lvl) == CORE_ENGINE_CONFIGURATION_ERROR);
}

static void test_timestamp_format(void) {
  char buf[32];
  size_t n = core_engine_format_timestamp_ns(12345, buf, sizeof(buf));
  assert(n == 5);
  assert(strcmp(buf, "12345") == 0);
}

int main(void) {
  test_status_buffer();
  test_ids();
  test_clock();
  test_state_machine();
  test_engine_config();
  test_timestamp_format();
  return 0;
}