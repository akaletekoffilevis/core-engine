add_executable(core_engine_smoke smoke.cpp)
target_link_libraries(core_engine_smoke PRIVATE core::engine)
add_test(NAME smoke COMMAND core_engine_smoke)
