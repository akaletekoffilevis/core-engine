# Examples are added per module. Each example is a small, independent program.

add_executable(example_basic_events basic-events/main.cpp)
target_link_libraries(example_basic_events PRIVATE core::engine)

add_executable(example_fifo_processing fifo-processing/main.cpp)
target_link_libraries(example_fifo_processing PRIVATE core::engine)

add_executable(example_task_scheduling task-scheduling/main.cpp)
target_link_libraries(example_task_scheduling PRIVATE core::engine)

add_executable(example_resource_management resource-management/main.cpp)
target_link_libraries(example_resource_management PRIVATE core::engine)
