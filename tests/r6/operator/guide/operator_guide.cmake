# MG-693 (R6-181) operator guide command check. Offline, read-only, `cmake -P` (no Python, no built binary).
# Included from tests/governance/CMakeLists.txt; the docs. prefix keeps it in the Release suite only.
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
add_test(NAME docs.r6_operator_guide_commands
         COMMAND ${CMAKE_COMMAND} "-DREPO=${PROJECT_SOURCE_DIR}"
                 -P "${PROJECT_SOURCE_DIR}/tests/r6/operator/guide/check_operator_guide.cmake")
set_tests_properties(docs.r6_operator_guide_commands PROPERTIES TIMEOUT 60
    PASS_REGULAR_EXPRESSION "r6_operator_guide_commands: OK [0-9]+ rows \\([0-9]+ exists, [0-9]+ planned\\); self-test 7/7 planted rejected")
