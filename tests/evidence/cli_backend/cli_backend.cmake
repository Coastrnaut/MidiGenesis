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
