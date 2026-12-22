# Per-area test list: evolution (Round 8 MG-1109). Included by tests/CMakeLists.txt with include(), so
# CMAKE_CURRENT_SOURCE_DIR is tests/ and CMAKE_CURRENT_BINARY_DIR is the tests build directory.

# MG-1109: the scoped paid request builder (modes S, S_nolock, W; T_S and T_W goldens; bench repair-text equality).
# Qt-free and offline: two synthetic dev briefs, no provider, no transport.
mg_test_program(mg_core_tests scoped_request_test evolution/scoped_request_test.cpp)
target_link_libraries(scoped_request_test PRIVATE mg_core)
mg_apply_flags(scoped_request_test)
add_test(NAME evolution.scoped_request COMMAND mg_core_tests scoped_request_test "${PROJECT_SOURCE_DIR}")
set_tests_properties(evolution.scoped_request PROPERTIES PASS_REGULAR_EXPRESSION "scoped_request_test: OK" TIMEOUT 120)
# MG-1255: core.bench_cell_turn_diagnostics. Model-arm cells record every checked plan answer (turn, first or repair,
# accepted, errors and their count); the report writes and reads the turns; offline cells have none. Scripted mock only.
mg_test_program(mg_core_tests bench_cell_turn_diagnostics_check evolution/cell_turns_check.cpp)
target_link_libraries(bench_cell_turn_diagnostics_check PRIVATE mg_core)
mg_apply_flags(bench_cell_turn_diagnostics_check)
add_test(NAME core.bench_cell_turn_diagnostics COMMAND mg_core_tests bench_cell_turn_diagnostics_check)
set_tests_properties(core.bench_cell_turn_diagnostics PROPERTIES PASS_REGULAR_EXPRESSION "bench_cell_turn_diagnostics_check: OK" TIMEOUT 120)
# MG-3103: core.bench_turns_full_diagnostics. Every turn keeps its full error list (no cut at 100); the report reader
# refuses a record with a cut list, a missing or misnumbered turn or a wrong kind (bench.turns_incomplete). Mock only.
mg_test_program(mg_core_tests bench_turns_full_check evolution/turns_full_check.cpp)
target_link_libraries(bench_turns_full_check PRIVATE mg_core)
mg_apply_flags(bench_turns_full_check)
add_test(NAME core.bench_turns_full_diagnostics COMMAND mg_core_tests bench_turns_full_check)
set_tests_properties(core.bench_turns_full_diagnostics PROPERTIES PASS_REGULAR_EXPRESSION "bench_turns_full_check: OK" TIMEOUT 120)
