# MG-975 (Round 7 HC): runner failure stand-ins, the recorded-input no-peek check, the fixture regeneration test and the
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

mg_test_program(mg_core_tests r7_recorded_inputs_no_peek "${PROJECT_SOURCE_DIR}/tests/r6/runner/recorded_inputs_no_peek.cpp")
target_link_libraries(r7_recorded_inputs_no_peek PRIVATE mg_test_harness)
mg_apply_flags(r7_recorded_inputs_no_peek)
add_test(NAME governance.r7_recorded_inputs_no_peek COMMAND mg_core_tests r7_recorded_inputs_no_peek
         --repo "${PROJECT_SOURCE_DIR}" --git "${_mg_r6_git}" --work "${CMAKE_CURRENT_BINARY_DIR}/r7_recorded_inputs_no_peek"
         --evidence "$<TARGET_FILE:mg_evidence>")
set_tests_properties(governance.r7_recorded_inputs_no_peek PROPERTIES LABELS governance TIMEOUT 600
                     PASS_REGULAR_EXPRESSION "r7_recorded_inputs_no_peek: OK")

add_test(NAME governance.r7_fixture_regeneration COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}"
         "-DBIN=$<TARGET_FILE_DIR:midigenesis_studio_core>" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r7_fixture_regeneration"
         -P "${PROJECT_SOURCE_DIR}/tests/r6/runner/fixture_regeneration.cmake")
set_tests_properties(governance.r7_fixture_regeneration PROPERTIES LABELS governance TIMEOUT 600
                     PASS_REGULAR_EXPRESSION "r7_fixture_regeneration: OK")

add_test(NAME governance.r7_residual_python COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}"
         "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r7_residual_python" -P "${PROJECT_SOURCE_DIR}/tests/r6/runner/residual_python.cmake")
set_tests_properties(governance.r7_residual_python PROPERTIES LABELS governance TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "r7_residual_python: OK")
