# RESUME MG-1954
Done: specify..tasks, analyze; implement T001-T011 committed (toolloop, stream, llm.cpp, records, check program, Qt case).
Next: T012 build mg_core_tests mg_qt_tests (token), run
`ctest --preset agent-ninja-release -R "^ai\.toolloop_truncated_code$|^test_local_compatible$|^test_tool_loop$|stream|role" -j 8 --timeout 900`,
then converge, then remove this file.
Known failures: none yet (not built).
