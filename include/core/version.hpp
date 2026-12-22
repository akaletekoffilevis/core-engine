#pragma once

#define CORE_ENGINE_VERSION_MAJOR 0
#define CORE_ENGINE_VERSION_MINOR 2
#define CORE_ENGINE_VERSION_PATCH 0
#define CORE_ENGINE_VERSION_STRING "0.2.0"

// Compile-time feature check for the public API surface.
#define CORE_ENGINE_HAS_PUBLIC_API 1

// Visibility macro for shared-library builds. Empty by default (static build).
#if defined(CORE_ENGINE_SHARED)
#if defined(_WIN32) || defined(__CYGWIN__)
#if defined(CORE_ENGINE_BUILDING)
#define CORE_ENGINE_API __declspec(dllexport)
#else
#define CORE_ENGINE_API __declspec(dllimport)
#endif
#else
#define CORE_ENGINE_API __attribute__((visibility("default")))
#endif
#else
#define CORE_ENGINE_API
#endif

// Deprecation marker.
#if defined(__has_cpp_attribute) && __has_cpp_attribute(deprecated)
#define CORE_ENGINE_DEPRECATED(msg) [[deprecated(msg)]]
#else
#define CORE_ENGINE_DEPRECATED(msg)
#endif

namespace core {

struct Version {
  int major = CORE_ENGINE_VERSION_MAJOR;
  int minor = CORE_ENGINE_VERSION_MINOR;
  int patch = CORE_ENGINE_VERSION_PATCH;
};

inline constexpr Version version() noexcept { return {}; }

} // namespace core
