# MG-975 (the platform plan HC): runner failure stand-ins, the recorded-input no-peek check, the fixture regeneration test and the
# residual-Python check (equivalence-checklist rows O2, O3, O9 and O10, section 5.5, rulings 6.4a; spec
# specs/975-mg-975-runner-standins-recorded-input-checks). Included from tests/governance/CMakeLists.txt inside its
# Python3_FOUND block, after the MG-972 runner program r6_runner_harness.
add_executable(mg_studio_failure_standin "${PROJECT_SOURCE_DIR}/tests/r6/runner/studio_failure_standin.cpp")
set_target_properties(mg_studio_failure_standin PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
mg_apply_flags(mg_studio_failure_standin)
add_test(NAME evidence.r7_runner_failure_standins COMMAND mg_core_tests r6_runner_harness failure_standins
         --repo "${PROJECT_SOURCE_DIR}" --python "${Python3_EXECUTABLE}" --git "${_mg_r6_git}"
         --standin "$<TARGET_FILE:mg_studio_failure_standin>")
set_tests_properties(evidence.r7_runner_failure_standins PROPERTIES LABELS evidence TIMEOUT 600
                     PASS_REGULAR_EXPRESSION "r7_runner_failure_standins: OK")

mg_r7_converted_test(NAME governance.r7_residual_python SCRIPT tests/r6/runner/residual_python.cmake ALLOW_INCLUDES ALLOW_LINKS OLD_HARNESS none)
add_test(NAME governance.r7_residual_python COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}"
         "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r7_residual_python" -P "${PROJECT_SOURCE_DIR}/tests/r6/runner/residual_python.cmake")
set_tests_properties(governance.r7_residual_python PROPERTIES LABELS governance TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "r7_residual_python: OK")
