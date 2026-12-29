# Minimal dependency-free benchmarks using std::chrono.
add_executable(core_bench core_bench.cpp)
target_link_libraries(core_bench PRIVATE core::engine)
target_compile_features(core_bench PRIVATE cxx_std_20)