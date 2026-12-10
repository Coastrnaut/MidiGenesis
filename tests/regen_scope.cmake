# Round 8 F14-F16 (MG-1059, MG-1060, MG-1061, MG-1070, MG-1071): scoped regeneration with locks, crossing notes, stale
# revision refusal and determinism; proposals, reject and undo; region context; motif development. Included from
# tests/CMakeLists.txt. Product checks link only mg_core (mg_core_tests); the independent comparison uses the separate
# oracle program mg_oracle_smf (MG-1037) and hand-written expectations only.
set(MG_REGEN_SCOPE "${CMAKE_CURRENT_SOURCE_DIR}/core_standalone/regen_scope")

# MG-1059: AC01 locks and outside notes exact, planted changes refused with the MG-1054 location text; AC02 collision
# and clip table; AC03 stale and out-of-scope refusals through compare-and-commit; AC05 determinism, diversity count,
# stored strategy resolution and atomic refusal.
mg_test_program(mg_core_tests regen_scope_core_check core_standalone/regen_scope_check.cpp)
target_link_libraries(regen_scope_core_check PRIVATE mg_core)
mg_apply_flags(regen_scope_core_check)
add_test(NAME core.regen_scope_standalone COMMAND mg_core_tests regen_scope_core_check)
set_tests_properties(core.regen_scope_standalone PROPERTIES PASS_REGULAR_EXPRESSION "regen_scope_check: OK")
# MG-1059 FR-014: the exported base, result and planted files read by the oracle and compared with boundary_golden.txt.
add_test(NAME core.regen_scope_oracle COMMAND ${CMAKE_COMMAND}
    "-DTOOL=$<TARGET_FILE:mg_core_tests>" "-DSMF=$<TARGET_FILE:mg_oracle_smf>"
    "-DGOLDEN=${MG_REGEN_SCOPE}/boundary_golden.txt" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/regen_scope_oracle"
    -P "${MG_REGEN_SCOPE}/RegenScopeOracle.cmake")
set_tests_properties(core.regen_scope_oracle PROPERTIES PASS_REGULAR_EXPRESSION "regen scope oracle: OK" TIMEOUT 300)
