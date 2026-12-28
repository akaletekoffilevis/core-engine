# CMake script verifying the install rules produce a usable package.
set(SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/..")
set(BUILD_DIR "${CMAKE_CURRENT_LIST_DIR}/../build/install_smoke")
set(INSTALL_DIR "${CMAKE_CURRENT_LIST_DIR}/../build/install_smoke_prefix")

# Allow the caller to smoke-test the shared (or static) install variant.
if(NOT DEFINED CORE_ENGINE_BUILD_SHARED)
  set(CORE_ENGINE_BUILD_SHARED OFF)
endif()

file(REMOVE_RECURSE "${BUILD_DIR}" "${INSTALL_DIR}")
file(MAKE_DIRECTORY "${BUILD_DIR}")

execute_process(
  COMMAND "${CMAKE_COMMAND}" -S "${SOURCE_DIR}" -B "${BUILD_DIR}"
          "-DCMAKE_INSTALL_PREFIX=${INSTALL_DIR}"
          -DCMAKE_BUILD_TYPE=Debug
          -DCORE_ENGINE_BUILD_TESTS=OFF
          -DCORE_ENGINE_BUILD_EXAMPLES=OFF
          "-DCORE_ENGINE_BUILD_SHARED=${CORE_ENGINE_BUILD_SHARED}"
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
if(NOT EXISTS "${INSTALL_DIR}/include/core_engine/core_engine.h")
  message(FATAL_ERROR "C ABI header not installed")
endif()

# Verify a downstream C++ consumer can configure, build, and link.
list(GET _config 0 _config_file)
get_filename_component(_config_dir "${_config_file}" DIRECTORY)
set(CONSUMER_DIR "${BUILD_DIR}/consumer")
file(MAKE_DIRECTORY "${CONSUMER_DIR}")
file(WRITE "${CONSUMER_DIR}/CMakeLists.txt"
  "cmake_minimum_required(VERSION 3.20)\n"
  "project(consumer LANGUAGES CXX)\n"
  "find_package(core_engine REQUIRED CONFIG)\n"
  "add_executable(consumer main.cpp)\n"
  "target_link_libraries(consumer PRIVATE core::engine)\n"
  "target_compile_features(consumer PRIVATE cxx_std_20)\n")
file(WRITE "${CONSUMER_DIR}/main.cpp"
  "#include \"core/core.hpp\"\n"
  "#include <iostream>\n"
  "int main() {\n"
  "  const auto v = core::version();\n"
  "  std::cout << v.major << \".\" << v.minor << \".\" << v.patch;\n"
  "  return (v.major == 0 && v.minor == 2 && v.patch == 0) ? 0 : 1;\n"
  "}\n")

execute_process(
  COMMAND "${CMAKE_COMMAND}" -S "${CONSUMER_DIR}" -B "${CONSUMER_DIR}/build"
          "-Dcore_engine_DIR=${_config_dir}"
          -DCMAKE_BUILD_TYPE=Debug
  RESULT_VARIABLE c_cfg_result
  OUTPUT_VARIABLE c_cfg_out
  ERROR_VARIABLE c_cfg_err
)
if(NOT c_cfg_result EQUAL 0)
  message(FATAL_ERROR "consumer configure failed:\n${c_cfg_out}\n${c_cfg_err}")
endif()

execute_process(
  COMMAND "${CMAKE_COMMAND}" --build "${CONSUMER_DIR}/build" --config Debug
  RESULT_VARIABLE c_build_result
  OUTPUT_VARIABLE c_build_out
  ERROR_VARIABLE c_build_err
)
if(NOT c_build_result EQUAL 0)
  message(FATAL_ERROR "consumer build failed:\n${c_build_out}\n${c_build_err}")
endif()

# Verify a downstream C consumer can link the C ABI facade.
set(C_CONSUMER_DIR "${BUILD_DIR}/c_consumer")
file(MAKE_DIRECTORY "${C_CONSUMER_DIR}")
file(WRITE "${C_CONSUMER_DIR}/CMakeLists.txt"
  "cmake_minimum_required(VERSION 3.20)\n"
  "project(c_consumer LANGUAGES C)\n"
  "find_package(core_engine REQUIRED CONFIG)\n"
  "add_executable(c_consumer main.c)\n"
  "set_target_properties(c_consumer PROPERTIES LINKER_LANGUAGE CXX)\n"
  "target_link_libraries(c_consumer PRIVATE core::engine_c)\n")
file(WRITE "${C_CONSUMER_DIR}/main.c"
  "#include \"core_engine/core_engine.h\"\n"
  "#include <string.h>\n"
  "int main(void) {\n"
  "  if (core_engine_abi_version() != 1u) return 1;\n"
  "  if (strcmp(core_engine_version_string(), \"0.2.0\") != 0) return 2;\n"
  "  return 0;\n"
  "}\n")

execute_process(
  COMMAND "${CMAKE_COMMAND}" -S "${C_CONSUMER_DIR}" -B "${C_CONSUMER_DIR}/build"
          "-Dcore_engine_DIR=${_config_dir}"
          -DCMAKE_BUILD_TYPE=Debug
  RESULT_VARIABLE c2_cfg_result
  OUTPUT_VARIABLE c2_cfg_out
  ERROR_VARIABLE c2_cfg_err
)
if(NOT c2_cfg_result EQUAL 0)
  message(FATAL_ERROR "C consumer configure failed:\n${c2_cfg_out}\n${c2_cfg_err}")
endif()

execute_process(
  COMMAND "${CMAKE_COMMAND}" --build "${C_CONSUMER_DIR}/build" --config Debug
  RESULT_VARIABLE c2_build_result
  OUTPUT_VARIABLE c2_build_out
  ERROR_VARIABLE c2_build_err
)
if(NOT c2_build_result EQUAL 0)
  message(FATAL_ERROR "C consumer build failed:\n${c2_build_out}\n${c2_build_err}")
endif()

message(STATUS "install smoke: OK")
