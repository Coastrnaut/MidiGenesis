# MG-966 (Round 7 HA): harness conversion base for groups HA-HE (MG-967..MG-982).
# Conversion guide: specs/966-mg-966-harness-conversion-base/quickstart.md (equivalence-checklist.md section 6).
#
#   mg_test_harness          static library of product-free helpers (subprocess, planted folders, test-only sha256 and
#                            JSON, OK-line report); links no product library and no Qt
#   mg_r7_converted_test()   registration of a converted test with its subject and its include and link allow-list,
#                            read from this call's text by governance.r7_test_oracle_allowlist (T1)
#   four CTests              core.r7_harness_helpers, governance.r7_test_oracle_allowlist,
#                            governance.r7_tests_no_holdout_names, governance.r7_harness_mutation_driver
set(MG_TEST_HARNESS_DIR "${CMAKE_CURRENT_LIST_DIR}")

add_library(mg_test_harness STATIC
    "${MG_TEST_HARNESS_DIR}/files.cpp"
    "${MG_TEST_HARNESS_DIR}/json_canon.cpp"
    "${MG_TEST_HARNESS_DIR}/subprocess.cpp")
set_target_properties(mg_test_harness PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
target_include_directories(mg_test_harness PUBLIC "${MG_TEST_HARNESS_DIR}")
if(NOT WIN32)
    find_package(Threads REQUIRED)
    target_link_libraries(mg_test_harness PRIVATE Threads::Threads)
endif()
mg_apply_flags(mg_test_harness)

# Test-only stand-in executable for mutation cases that point a product-tool variable (for example
# MG_REPO_CHECK_EXE) at a planted behaviour (exit code, planted ledger change or tag, copied dump, proxy with one
# planted request fault); see standin/tool_standin.cpp.
add_executable(mg_tool_standin "${MG_TEST_HARNESS_DIR}/standin/tool_standin.cpp")
set_target_properties(mg_tool_standin PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
target_link_libraries(mg_tool_standin PRIVATE mg_test_harness)
mg_apply_flags(mg_tool_standin)

# mg_r7_converted_test(
#     NAME <ctest name or pattern>
#     PROGRAM <name> RUNNER <mg_core_tests|mg_qt_tests|mg_studio_tests> SOURCES <src>...   # C++ form
#     SCRIPT <repo-relative cmake -P script>                                               # or script form
#     SUBJECT_HEADERS <hdr>... SUBJECT_LIBS <lib>...
#     ALLOW_INCLUDES <hdr>...  ALLOW_LINKS <lib>...        # both keywords required, lists may be empty
#     FIXTURES <dir>... OLD_HARNESS <path|none> SUBPROCESS_SCRIPTS <path>...)
# The C++ form declares the program (mg_test_program) and links exactly mg_test_harness plus ALLOW_LINKS. It never
# calls add_test: the caller keeps its add_test / set_tests_properties text (T2). Contract:
# specs/966-mg-966-harness-conversion-base/contracts/registration.md.
function(mg_r7_converted_test)
    set(_one NAME PROGRAM RUNNER SCRIPT OLD_HARNESS)
    set(_multi SOURCES SUBJECT_HEADERS SUBJECT_LIBS ALLOW_INCLUDES ALLOW_LINKS FIXTURES SUBPROCESS_SCRIPTS)
    cmake_parse_arguments(PARSE_ARGV 0 R "" "${_one}" "${_multi}")
    if(R_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR "mg_r7_converted_test(${R_NAME}): unknown arguments ${R_UNPARSED_ARGUMENTS}")
    endif()
    if(NOT R_NAME)
        message(FATAL_ERROR "mg_r7_converted_test: NAME is required")
    endif()
    foreach(_kw ALLOW_INCLUDES ALLOW_LINKS)
        if(NOT "${_kw}" IN_LIST ARGN)
            message(FATAL_ERROR "mg_r7_converted_test(${R_NAME}): the ${_kw} keyword is required (an empty list is allowed)")
        endif()
    endforeach()
    set(_cpp FALSE)
    if(R_PROGRAM OR R_RUNNER OR R_SOURCES)
        set(_cpp TRUE)
    endif()
    if(_cpp AND R_SCRIPT)
        message(FATAL_ERROR "mg_r7_converted_test(${R_NAME}): give PROGRAM+RUNNER+SOURCES or SCRIPT, not both")
    endif()
    if(NOT _cpp AND NOT R_SCRIPT)
        message(FATAL_ERROR "mg_r7_converted_test(${R_NAME}): give PROGRAM+RUNNER+SOURCES or SCRIPT")
    endif()
    if(_cpp)
        if(NOT R_PROGRAM OR NOT R_RUNNER OR NOT R_SOURCES)
            message(FATAL_ERROR "mg_r7_converted_test(${R_NAME}): the C++ form needs PROGRAM, RUNNER and SOURCES")
        endif()
        mg_test_program(${R_RUNNER} ${R_PROGRAM} ${R_SOURCES})
        target_link_libraries(${R_PROGRAM} PRIVATE mg_test_harness ${R_ALLOW_LINKS})
        target_include_directories(${R_PROGRAM} PRIVATE "${MG_TEST_HARNESS_DIR}")
        mg_apply_flags(${R_PROGRAM})
    endif()
    set_property(GLOBAL APPEND PROPERTY MG_R7_CONVERTED_TESTS "${R_NAME}")
endfunction()

# ---- core.r7_harness_helpers (US4): the helpers' own self-test with a stand-in child program; the child's
# planted-fail mode proves a failed check suppresses the OK line.
mg_r7_converted_test(
    NAME core.r7_harness_helpers
    PROGRAM r7_harness_selftest RUNNER mg_core_tests
    SOURCES "${MG_TEST_HARNESS_DIR}/selftest/harness_selftest.cpp" "${MG_TEST_HARNESS_DIR}/selftest/harness_child.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES
    ALLOW_LINKS
    OLD_HARNESS none)
add_test(NAME core.r7_harness_helpers COMMAND mg_core_tests r7_harness_selftest $<TARGET_FILE:mg_core_tests>)
set_tests_properties(core.r7_harness_helpers PROPERTIES LABELS core TIMEOUT 120
                     PASS_REGULAR_EXPRESSION "r7_harness_helpers: OK")

# ---- governance.r7_test_oracle_allowlist (US1, T1).
add_test(NAME governance.r7_test_oracle_allowlist
         COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r7_test_oracle_allowlist"
                 -P "${PROJECT_SOURCE_DIR}/tests/governance/portability/test_oracle_allowlist.cmake")
# TIMEOUT 600 (was 120): it reads every converted test; 36 s alone, 71 s in gate 1220m, 237 s on a loaded machine.
set_tests_properties(governance.r7_test_oracle_allowlist PROPERTIES LABELS governance TIMEOUT 600
                     PASS_REGULAR_EXPRESSION "r7_test_oracle_allowlist: OK")

# ---- governance.r7_tests_no_holdout_names (US3, 6.5).
add_test(NAME governance.r7_tests_no_holdout_names
         COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r7_tests_no_holdout_names"
                 -P "${PROJECT_SOURCE_DIR}/tests/governance/portability/tests_no_holdout_names.cmake")
set_tests_properties(governance.r7_tests_no_holdout_names PROPERTIES LABELS governance TIMEOUT 600
                     PASS_REGULAR_EXPRESSION "r7_tests_no_holdout_names: OK")

# ---- governance.r7_harness_mutation_driver (US2, T2): driver, map lint and property comparison on plantings.
add_test(NAME governance.r7_harness_mutation_driver
         COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r7_harness_mutation_driver"
                 -P "${PROJECT_SOURCE_DIR}/tests/governance/portability/harness_mutation_driver_test.cmake")
set_tests_properties(governance.r7_harness_mutation_driver PROPERTIES LABELS governance TIMEOUT 120
                     PASS_REGULAR_EXPRESSION "r7_harness_mutation_driver: OK")
