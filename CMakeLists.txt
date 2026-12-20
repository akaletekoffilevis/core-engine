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

add_library(core_engine)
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

if(CORE_ENGINE_BUILD_TESTS)
  add_subdirectory(tests)
endif()

if(CORE_ENGINE_BUILD_BENCHMARKS)
  add_subdirectory(benchmarks)
endif()

if(CORE_ENGINE_BUILD_EXAMPLES)
  add_subdirectory(examples)
endif()
