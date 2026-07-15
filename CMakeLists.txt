cmake_minimum_required(VERSION 3.16)

project(main)

# Enable verbose output
set(CMAKE_VERBOSE_MAKEFILE ON)

include_directories(EEQ)

# Add compiler flags for gcov coverage
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fprofile-arcs -ftest-coverage")
set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -fprofile-arcs -ftest-coverage")

add_executable(main tests.c state_machine.c EEQ/event_queue.c state_machine_viz.c)

# Same tests built with the dense event-lookup path (ESM_SAVE_SPACE=1).
# Smaller MAX_EVENTS_PER_STATE proves the footprint win: sparse/large event ids
# only need slots for actual transitions per state, not max(event_id)+1.
add_executable(main_save_space tests.c state_machine.c EEQ/event_queue.c state_machine_viz.c)
target_compile_definitions(main_save_space PRIVATE ESM_SAVE_SPACE=1 MAX_EVENTS_PER_STATE=5)

install(TARGETS main)

enable_testing()
add_test(NAME main COMMAND main)
add_test(NAME main_save_space COMMAND main_save_space)

# Add custom target for lcov coverage reports (both ESM_SAVE_SPACE variants)
add_custom_target(lcov_coverage
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/lcov_coverage
    # Reset counters for both builds
    COMMAND lcov --zerocounters --directory ${CMAKE_BINARY_DIR}/CMakeFiles/main.dir/
    COMMAND lcov --zerocounters --directory ${CMAKE_BINARY_DIR}/CMakeFiles/main_save_space.dir/
    # Run both test binaries
    COMMAND $<TARGET_FILE:main>
    COMMAND $<TARGET_FILE:main_save_space>
    # Capture each variant, then merge so both #if paths appear in the report
    COMMAND lcov --capture
        --directory ${CMAKE_BINARY_DIR}/CMakeFiles/main.dir/
        --output-file ${CMAKE_BINARY_DIR}/lcov_coverage/coverage_main.info
    COMMAND lcov --capture
        --directory ${CMAKE_BINARY_DIR}/CMakeFiles/main_save_space.dir/
        --output-file ${CMAKE_BINARY_DIR}/lcov_coverage/coverage_save_space.info
    COMMAND lcov
        --add-tracefile ${CMAKE_BINARY_DIR}/lcov_coverage/coverage_main.info
        --add-tracefile ${CMAKE_BINARY_DIR}/lcov_coverage/coverage_save_space.info
        --output-file ${CMAKE_BINARY_DIR}/lcov_coverage/coverage.info
    COMMAND lcov --remove ${CMAKE_BINARY_DIR}/lcov_coverage/coverage.info
        --output-file ${CMAKE_BINARY_DIR}/lcov_coverage/filtered_coverage.info
        '*EEQ*'
        '*tests.c'
    COMMAND genhtml ${CMAKE_BINARY_DIR}/lcov_coverage/filtered_coverage.info
        --output-directory ${CMAKE_BINARY_DIR}/lcov_coverage/html
    DEPENDS main main_save_space
    COMMENT "Generating lcov coverage reports (default + ESM_SAVE_SPACE=1)"
)
