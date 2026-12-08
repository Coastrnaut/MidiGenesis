# Contract: per-test command lines and pass lines after conversion

| CTest | New COMMAND (arguments unchanged after the program) | Pass condition (unchanged) |
|---|---|---|
| governance.workspace_schema_oracle | `mg_qt_tests workspace_schema_oracle` | `workspace_schema_oracle: OK` |
| governance.workspace_envelope_oracle | `mg_core_tests workspace_envelope_oracle $<TARGET_FILE:mg_core_tests> --program workspace_envelope_core_check <bin>/workspace_envelope_oracle` | `workspace_envelope_oracle: OK` |
| governance.reconcile_no_side_effects | `mg_core_tests reconcile_no_side_effects` (ENVIRONMENT MG_REPO_CHECK_EXE) | `reconcile no side effects: OK`, TIMEOUT 600 |
| workspace.ws_cli_process | `mg_core_tests ws_cli_check <ws> <qt_tests> --program workspace_lock_holder <midigenesis> <work> <ws_mcp>` | `ws_cli_check: OK`, RUN_SERIAL |
| core.timeline_readonly | `${CMAKE_COMMAND} -DROOT=<src> -P tests/scripts/timeline_readonly_check.cmake` | `timeline readonly: OK`, TIMEOUT 60 |
| benchmark.round1_tool_mutation | `${CMAKE_COMMAND} -DROOT=<src> -P tests/scripts/test_baseline_tool.cmake` (ENVIRONMENT MG_BASELINE_TOOL, MG_BASELINE_TOOL_PROGRAM) | exit status 0 |
| governance.workspace_sqlite_oracle / workspace_fault_oracle | unchanged Python until D2 accepted | unchanged |

Each program's stdout keeps the old informational lines where a pass expression or a reviewer relies on them (for
example `ran <tool>: exit <n>`); failure lines start with `FAIL`/`ERROR` as before.
