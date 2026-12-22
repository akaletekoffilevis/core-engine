#include "core_engine/core_engine.h"

#include <stdio.h>
#include <string.h>

int main(void) {
  if (core_engine_version_major() != 0) return 1;
  if (core_engine_version_minor() != 2) return 2;
  if (core_engine_version_patch() != 0) return 3;
  if (strcmp(core_engine_version_string(), "0.2.0") != 0) return 4;
  if (core_engine_abi_version() != 1) return 5;
  return 0;
}