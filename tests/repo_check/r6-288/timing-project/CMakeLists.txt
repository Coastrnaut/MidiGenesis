# Fixture project of governance.r6_perf_runner_cmake (MG-864): the build timing runner times its configure, builds,
# touch builds and tests in seconds. No compiler language; one custom target depends on the three touch files.
cmake_minimum_required(VERSION 3.25)
project(MgTimingFixture LANGUAGES NONE)
set(_inputs "${CMAKE_CURRENT_SOURCE_DIR}/src/test.txt" "${CMAKE_CURRENT_SOURCE_DIR}/src/core.txt"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/ast.txt")
add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/fixture.stamp"
    COMMAND "${CMAKE_COMMAND}" -E touch "${CMAKE_CURRENT_BINARY_DIR}/fixture.stamp"
    DEPENDS ${_inputs} VERBATIM)
add_custom_target(fixture_build ALL DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/fixture.stamp")
enable_testing()
add_test(NAME fixture.ok COMMAND "${CMAKE_COMMAND}" -E echo "fixture ok")
