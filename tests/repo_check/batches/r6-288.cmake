# Batch plan item 288 (MG-864): the performance gate, build timing and campaign runners as CMake scripts
# (cmake/perf_gate.cmake, cmake/build_timing.cmake, cmake/campaign.cmake). Parity record
# tests/repo_check/parity/r6-288.json (full lines in .autonomy/evidence/MG-864/parity.md).
#
# Stand-in for the gate benchmarks and the consolidated test runners in governance.r6_perf_runner_cmake: answers
# --list, writes recorded reports, records its arguments, can overrun a timeout (standard C++ only, no Qt, no window).
add_executable(mg_perf_standin "${CMAKE_CURRENT_SOURCE_DIR}/repo_check/drivers/perf_standin.cpp")
mg_apply_flags(mg_perf_standin)
# MG-864: every runner against the stand-in, a fixture CMake project and a small real campaign; the gate run folder is
# checked with mg_repo_check performance-gate (the plan item 276 checks); guide and portability checks. The registration joins
# MG_REPO_CHECK_REGISTRATIONS under performance-gate so governance.r6_repo_check_batch_parity checks its record.
add_test(NAME governance.r6_perf_runner_cmake
    COMMAND ${CMAKE_COMMAND}
        "-DMG_ROOT=${PROJECT_SOURCE_DIR}"
        "-DMG_STANDIN=$<TARGET_FILE:mg_perf_standin>"
        "-DMG_REPO_CHECK=$<TARGET_FILE:mg_repo_check>"
        "-DMG_CLI=$<TARGET_FILE:midigenesis>"
        "-DMG_WORK=${CMAKE_BINARY_DIR}/repo_check/governance.r6_perf_runner_cmake"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/repo_check/drivers/r6-288-perf-runners.cmake")
set_tests_properties(governance.r6_perf_runner_cmake PROPERTIES PASS_REGULAR_EXPRESSION "perf runners cmake: OK"
    TIMEOUT 600)
set_property(GLOBAL APPEND PROPERTY MG_REPO_CHECK_REGISTRATIONS "governance.r6_perf_runner_cmake\tperformance-gate")
