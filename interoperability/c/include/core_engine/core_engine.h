/* Stable C ABI facade for CORE ENGINE (0.1.0).
 * This header is the public C contract; it intentionally exposes no C++ types.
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

CORE_ENGINE_C_API uint32_t core_engine_abi_version(void);
CORE_ENGINE_C_API uint32_t core_engine_version_major(void);
CORE_ENGINE_C_API uint32_t core_engine_version_minor(void);
CORE_ENGINE_C_API uint32_t core_engine_version_patch(void);
CORE_ENGINE_C_API const char* core_engine_version_string(void);

#ifdef __cplusplus
}
#endif

#endif /* CORE_ENGINE_H */