# CMake script verifying the install rules produce a usable package.
set(SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/..")
set(BUILD_DIR "${CMAKE_CURRENT_LIST_DIR}/../build/install_smoke")
set(INSTALL_DIR "${CMAKE_CURRENT_LIST_DIR}/../build/install_smoke_prefix")

file(REMOVE_RECURSE "${BUILD_DIR}" "${INSTALL_DIR}")
file(MAKE_DIRECTORY "${BUILD_DIR}")

execute_process(
  COMMAND "${CMAKE_COMMAND}" -S "${SOURCE_DIR}" -B "${BUILD_DIR}"
          "-DCMAKE_INSTALL_PREFIX=${INSTALL_DIR}"
          -DCMAKE_BUILD_TYPE=Debug
          -DCORE_ENGINE_BUILD_TESTS=OFF
          -DCORE_ENGINE_BUILD_EXAMPLES=OFF
  RESULT_VARIABLE cfg_result
  OUTPUT_VARIABLE cfg_out
  ERROR_VARIABLE cfg_err
)
if(NOT cfg_result EQUAL 0)
  message(FATAL_ERROR "configure failed:\n${cfg_out}\n${cfg_err}")
endif()

execute_process(
  COMMAND "${CMAKE_COMMAND}" --build "${BUILD_DIR}" --config Debug
  RESULT_VARIABLE build_result
  OUTPUT_VARIABLE build_out
  ERROR_VARIABLE build_err
)
if(NOT build_result EQUAL 0)
  message(FATAL_ERROR "build failed:\n${build_out}\n${build_err}")
endif()

execute_process(
  COMMAND "${CMAKE_COMMAND}" --install "${BUILD_DIR}" --config Debug
  RESULT_VARIABLE install_result
  OUTPUT_VARIABLE install_out
  ERROR_VARIABLE install_err
)
if(NOT install_result EQUAL 0)
  message(FATAL_ERROR "install failed:\n${install_out}\n${install_err}")
endif()

# Verify installed files (libdir-agnostic)
file(GLOB_RECURSE _targets "${INSTALL_DIR}/*core_engineTargets.cmake")
if(NOT _targets)
  message(FATAL_ERROR "exported targets not installed")
endif()
file(GLOB_RECURSE _config "${INSTALL_DIR}/*core_engineConfig.cmake")
if(NOT _config)
  message(FATAL_ERROR "package config not installed")
endif()
file(GLOB_RECURSE _version "${INSTALL_DIR}/*core_engineConfigVersion.cmake")
if(NOT _version)
  message(FATAL_ERROR "package version file not installed")
endif()
if(NOT EXISTS "${INSTALL_DIR}/include/core/core.hpp")
  message(FATAL_ERROR "umbrella header not installed")
endif()

message(STATUS "install smoke: OK")
