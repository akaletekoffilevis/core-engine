cmake_minimum_required(VERSION 3.20)

project(core-engine
  VERSION 0.1.0
  DESCRIPTION "Generic algorithmic engine for events, decisions, resources and execution"
  LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(CORE_ENGINE_BUILD_TESTS "Build tests" ON)
option(CORE_ENGINE_BUILD_BENCHMARKS "Build benchmarks" OFF)
option(CORE_ENGINE_BUILD_EXAMPLES "Build examples" ON)
option(CORE_ENGINE_BUILD_SHARED "Build shared library (not yet supported in 0.1.0)" OFF)
if(CORE_ENGINE_BUILD_SHARED)
  message(FATAL_ERROR "Shared library builds are not yet supported in 0.1.0: no public symbols are exported. Use the default static build.")
endif()

if(CORE_ENGINE_BUILD_SHARED)
  add_library(core_engine SHARED)
  target_compile_definitions(core_engine PRIVATE CORE_ENGINE_SHARED CORE_ENGINE_BUILDING)
  target_compile_definitions(core_engine INTERFACE CORE_ENGINE_SHARED)
else()
  add_library(core_engine STATIC)
endif()
add_library(core::engine ALIAS core_engine)

target_include_directories(core_engine
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_compile_features(core_engine PUBLIC cxx_std_20)

# Sources will be added per module as they are implemented.
target_sources(core_engine
  PRIVATE
    src/application/engine.cpp
    src/configuration/EngineConfiguration.cpp
    src/events/EventBus.cpp
    src/events/EventDispatcher.cpp
    src/events/EventRegistry.cpp
    src/events/EventType.cpp
    src/infrastructure/Clock.cpp
    src/infrastructure/IdentifierGenerator.cpp
)

if(MSVC)
  target_compile_options(core_engine PRIVATE /W4 /permissive-)
else()
  target_compile_options(core_engine PRIVATE -Wall -Wextra -Wpedantic)
endif()

include(CTest)

include(GNUInstallDirs)

# Install rules
set_target_properties(core_engine PROPERTIES EXPORT_NAME engine)

install(TARGETS core_engine
  EXPORT core_engineTargets
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
  INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

install(EXPORT core_engineTargets
  FILE core_engineTargets.cmake
  NAMESPACE core::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/core_engine
)

# Package config and version files
include(CMakePackageConfigHelpers)
configure_package_config_file(
  ${CMAKE_CURRENT_SOURCE_DIR}/cmake/core_engineConfig.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/core_engineConfig.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/core_engine
)
write_basic_package_version_file(
  ${CMAKE_CURRENT_BINARY_DIR}/core_engineConfigVersion.cmake
  VERSION ${PROJECT_VERSION}
  COMPATIBILITY SameMinorVersion
)
install(FILES
  ${CMAKE_CURRENT_BINARY_DIR}/core_engineConfig.cmake
  ${CMAKE_CURRENT_BINARY_DIR}/core_engineConfigVersion.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/core_engine
)

if(CORE_ENGINE_BUILD_TESTS)
  add_subdirectory(tests)
endif()

if(CORE_ENGINE_BUILD_BENCHMARKS)
  add_subdirectory(benchmarks)
endif()

if(CORE_ENGINE_BUILD_EXAMPLES)
  add_subdirectory(examples)
endif()
