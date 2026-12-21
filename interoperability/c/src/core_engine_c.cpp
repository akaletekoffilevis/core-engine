#include "core_engine/core_engine.h"
#include "core/version.hpp"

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