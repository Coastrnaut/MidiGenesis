# Group D of the Claude Code CLI experiment backend (MG-1220..1224), included at the end of tests/evidence/CMakeLists.txt.
# Every fixture is synthetic and labelled mock: true; no test starts a real CLI or contacts a provider.

# MG-1221: cell backend record contract (mg_evidence backend-fields).
add_test(NAME evidence.r8_cli_backend_fields
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DSRC=${CMAKE_CURRENT_LIST_DIR}"
                 "-DWORK=${CMAKE_BINARY_DIR}/evidence/r8_cli_backend_fields" -P "${CMAKE_CURRENT_LIST_DIR}/fields.cmake")
set_tests_properties(evidence.r8_cli_backend_fields PROPERTIES LABELS evidence TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "r8_cli_backend_fields: OK")

# MG-1222: API and CLI cells never pooled (mg_evidence backend-check).
add_test(NAME evidence.r8_cli_backend_check
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DSRC=${CMAKE_CURRENT_LIST_DIR}"
                 "-DWORK=${CMAKE_BINARY_DIR}/evidence/r8_cli_backend_check" -P "${CMAKE_CURRENT_LIST_DIR}/check.cmake")
set_tests_properties(evidence.r8_cli_backend_check PROPERTIES LABELS evidence TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "r8_cli_backend_check: OK")

# MG-1220: announced lane switch to the CLI and the per-cell guard (mg_evidence lane-switch announce|guard).
add_test(NAME evidence.r8_lane_switch
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DSRC=${CMAKE_CURRENT_LIST_DIR}"
                 "-DWORK=${CMAKE_BINARY_DIR}/evidence/r8_lane_switch" -P "${CMAKE_CURRENT_LIST_DIR}/switch.cmake")
set_tests_properties(evidence.r8_lane_switch PROPERTIES LABELS evidence TIMEOUT 300 PASS_REGULAR_EXPRESSION "r8_lane_switch: OK")

# MG-1224: the CLI backend runbook's commands match the built tools' help (docs check, help output only).
add_test(NAME docs.r8_cli_runbook
         COMMAND ${CMAKE_COMMAND} "-DEVIDENCE=$<TARGET_FILE:mg_evidence>" "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>"
                 "-DRUNBOOK=${CMAKE_SOURCE_DIR}/docs/lab/engineering/runs/cli-backend-runbook.md"
                 -P "${CMAKE_CURRENT_LIST_DIR}/runbook.cmake")
set_tests_properties(docs.r8_cli_runbook PROPERTIES LABELS docs TIMEOUT 300 PASS_REGULAR_EXPRESSION "cli-runbook: OK commands=")
add_test(NAME docs.r8_cli_runbook_selftest
         COMMAND ${CMAKE_COMMAND} "-DEVIDENCE=$<TARGET_FILE:mg_evidence>" "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>"
                 "-DSRC=${CMAKE_CURRENT_LIST_DIR}" -DSELF_TEST=ON -P "${CMAKE_CURRENT_LIST_DIR}/runbook.cmake")
set_tests_properties(docs.r8_cli_runbook_selftest PROPERTIES LABELS docs TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "cli-runbook self-test: OK")
