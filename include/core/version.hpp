#pragma once

#define CORE_ENGINE_VERSION_MAJOR 0
#define CORE_ENGINE_VERSION_MINOR 1
#define CORE_ENGINE_VERSION_PATCH 0
#define CORE_ENGINE_VERSION_STRING "0.1.0"

namespace core {

struct Version {
  int major = CORE_ENGINE_VERSION_MAJOR;
  int minor = CORE_ENGINE_VERSION_MINOR;
  int patch = CORE_ENGINE_VERSION_PATCH;
};

inline constexpr Version version() noexcept { return {}; }

} // namespace core
