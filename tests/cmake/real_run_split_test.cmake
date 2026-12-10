# MG-1081 (Round 8): the paid-run client is its own executable, never a test program (build.real_run_split).
#   cmake -DSOURCE=<repo> -DBUILD_DIR=<build under test> [-DREAL_RUN=ON|OFF] -P real_run_split_test.cmake
# Configure-time facts only; mg_real_run is never started:
#   - no test runner holds the program real_validation (tests/qt/CMakeLists.txt registers none, the runner guard in
#     tests/cmake/MidiGenesisTestRunners.cmake refuses one) (SC-001);
#   - the mg_real_run target exists in the build under test when MIDIGENESIS_BUILD_REAL_RUN is ON and not when OFF, and the
#     mock tests stay configured either way (SC-003);
#   - the executable is defined only inside if(MIDIGENESIS_BUILD_REAL_RUN) and has no install rule (FR-004, FR-006);
#   - the tier reconciliation refuses it as a test's executable (cmake/tier_manifest.cmake, FR-005; planted cases T8/T9
#     in tests/cmake/tiers_test.cmake).
# Prints `real_run_split: OK` last.
cmake_minimum_required(VERSION 3.25)
foreach(v SOURCE BUILD_DIR)
    if(NOT ${v})
        message(FATAL_ERROR "real_run_split: ${v} is required")
    endif()
endforeach()
set(fails 0)
macro(check cond what)
    if(NOT (${cond}))
        message("real_run_split: FAIL ${what}")
        math(EXPR fails "${fails} + 1")
    endif()
endmacro()

file(READ "${SOURCE}/tests/qt/CMakeLists.txt" qt)
string(FIND "${qt}" "mg_test_program(mg_qt_tests real_validation" reg)
check("reg EQUAL -1" "tests/qt/CMakeLists.txt still registers real_validation as a test program")
string(REGEX MATCH "if\(MIDIGENESIS_BUILD_REAL_RUN\)[^\n]*\n[ ]*add_executable\(mg_real_run " guarded "${qt}")
check("guarded" "add_executable(mg_real_run is not the first statement inside if(MIDIGENESIS_BUILD_REAL_RUN)")
string(REGEX MATCHALL "add_executable\(mg_real_run " defs "${qt}")
list(LENGTH defs ndefs)
check("ndefs EQUAL 1" "mg_real_run is defined ${ndefs} times")
string(FIND "${qt}" "target_link_libraries(test_real_validation_authz PRIVATE mg_real_validation)" mock_reg)
check("NOT mock_reg EQUAL -1" "the mock tests no longer link the command library")

file(READ "${SOURCE}/tests/cmake/MidiGenesisTestRunners.cmake" runners)
string(FIND "${runners}" "p STREQUAL \"real_validation\"" guard)
check("NOT guard EQUAL -1" "the runner guard against real_validation is missing")

file(READ "${SOURCE}/cmake/MidiGenesisInstall.cmake" inst)
string(FIND "${inst}" "mg_real_run" installed)
check("installed EQUAL -1" "cmake/MidiGenesisInstall.cmake names mg_real_run (no install rule allowed)")

file(READ "${SOURCE}/cmake/tier_manifest.cmake" tiers)
string(FIND "${tiers}" "paid program" refusal)
check("NOT refusal EQUAL -1" "the tier reconciliation does not refuse mg_real_run")

# The build under test: the option's cached value decides whether the target must exist.
set(want "${REAL_RUN}")
if(want STREQUAL "" AND EXISTS "${BUILD_DIR}/CMakeCache.txt")
    file(STRINGS "${BUILD_DIR}/CMakeCache.txt" opt REGEX "^MIDIGENESIS_BUILD_REAL_RUN:BOOL=")
    string(REGEX REPLACE "^.*=" "" want "${opt}")
endif()
set(graph "")
foreach(f build.ninja MidiGenesis.sln)
    if(EXISTS "${BUILD_DIR}/${f}")
        file(READ "${BUILD_DIR}/${f}" graph)
        break()
    endif()
endforeach()
if(graph STREQUAL "")
    message("real_run_split: SKIPPED the target check (no build.ninja or solution in ${BUILD_DIR})")
else()
    string(FIND "${graph}" "mg_real_run" has_target)
    string(FIND "${graph}" "test_real_validation_authz" has_mock)
    check("NOT has_mock EQUAL -1" "the mock tests are not configured in the build under test")
    if(want)
        check("NOT has_target EQUAL -1" "MIDIGENESIS_BUILD_REAL_RUN=${want} but the build has no mg_real_run target")
    else()
        check("has_target EQUAL -1" "MIDIGENESIS_BUILD_REAL_RUN=${want} but the build has an mg_real_run target")
    endif()
endif()

if(fails GREATER 0)
    message(FATAL_ERROR "real_run_split: ${fails} failure(s)")
endif()
message("real_run_split: OK")
