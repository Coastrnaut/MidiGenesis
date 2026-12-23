# Group D of the Claude Code CLI experiment backend (MG-1220..1224), included at the end of tests/evidence/CMakeLists.txt.
# Every fixture is synthetic and labelled mock: true; no test starts a real CLI or contacts a provider.

# MG-1221: cell backend record contract (mg_evidence backend-fields).
add_test(NAME evidence.cli_backend_fields
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DSRC=${CMAKE_CURRENT_LIST_DIR}"
                 "-DWORK=${CMAKE_BINARY_DIR}/evidence/cli_backend_fields" -P "${CMAKE_CURRENT_LIST_DIR}/fields.cmake")
set_tests_properties(evidence.cli_backend_fields PROPERTIES LABELS evidence TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "cli_backend_fields: OK")

# MG-1222: API and CLI cells never pooled (mg_evidence backend-check).
add_test(NAME evidence.cli_backend_check
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DSRC=${CMAKE_CURRENT_LIST_DIR}"
                 "-DWORK=${CMAKE_BINARY_DIR}/evidence/cli_backend_check" -P "${CMAKE_CURRENT_LIST_DIR}/check.cmake")
set_tests_properties(evidence.cli_backend_check PROPERTIES LABELS evidence TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "cli_backend_check: OK")

# MG-1220: announced lane switch to the CLI and the per-cell guard (mg_evidence lane-switch announce|guard).
add_test(NAME evidence.lane_switch
         COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DSRC=${CMAKE_CURRENT_LIST_DIR}"
                 "-DWORK=${CMAKE_BINARY_DIR}/evidence/lane_switch" -P "${CMAKE_CURRENT_LIST_DIR}/switch.cmake")
set_tests_properties(evidence.lane_switch PROPERTIES LABELS evidence TIMEOUT 300 PASS_REGULAR_EXPRESSION "lane_switch: OK")

# MG-1224: the CLI backend runbook's commands match the built tools' help (docs check, help output only). MG-3467: the
# mg_real_run lines too, against `mg_real_run --help` (help only: it reads and sends nothing; the client stays outside
# every test's command, which is cmake).
set(_mg_real_run_help "")
if(TARGET mg_real_run)
    set(_mg_real_run_help "-DREAL_RUN=$<TARGET_FILE:mg_real_run>")
endif()
add_test(NAME docs.cli_runbook
         COMMAND ${CMAKE_COMMAND} "-DEVIDENCE=$<TARGET_FILE:mg_evidence>" "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>" ${_mg_real_run_help}
                 "-DRUNBOOK=${CMAKE_SOURCE_DIR}/docs/lab/engineering/runs/cli-backend-runbook.md"
                 -P "${CMAKE_CURRENT_LIST_DIR}/runbook.cmake")
set_tests_properties(docs.cli_runbook PROPERTIES LABELS docs TIMEOUT 300 PASS_REGULAR_EXPRESSION "cli-runbook: OK commands=")
add_test(NAME docs.cli_runbook_selftest
         COMMAND ${CMAKE_COMMAND} "-DEVIDENCE=$<TARGET_FILE:mg_evidence>" "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>" ${_mg_real_run_help}
                 "-DSRC=${CMAKE_CURRENT_LIST_DIR}" -DSELF_TEST=ON -P "${CMAKE_CURRENT_LIST_DIR}/runbook.cmake")
set_tests_properties(docs.cli_runbook_selftest PROPERTIES LABELS docs TIMEOUT 300
                     PASS_REGULAR_EXPRESSION "cli-runbook self-test: OK")
