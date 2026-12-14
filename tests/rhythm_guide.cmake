# MG-1063 (the refactor plan F18-a): rhythm guide, guided bass bi_kick_guided/1, swing, kick/bass relationship and the opt-in
# coordinated song route with the default-route parity pins. Qt-free; links only mg_core. Included from
# tests/CMakeLists.txt.

mg_test_program(mg_core_tests rhythm_guide_check core_standalone/rhythm_guide_check.cpp)
target_link_libraries(rhythm_guide_check PRIVATE mg_core)
mg_apply_flags(rhythm_guide_check)
add_test(NAME core.rhythm_guide COMMAND mg_core_tests rhythm_guide_check)
set_tests_properties(core.rhythm_guide PROPERTIES PASS_REGULAR_EXPRESSION "rhythm_guide_check: OK" TIMEOUT 300)

# MG-3496: clauses of MG-1063 (beat delay in the exported MIDI, kick budget, scoped merge, delay apart from swing,
# swing by region, constant bass lag). Written and compiled, not run.
mg_test_program(mg_core_tests rhythm_guide_clauses_check core_standalone/rhythm_guide_clauses_check.cpp)
target_link_libraries(rhythm_guide_clauses_check PRIVATE mg_core)
mg_apply_flags(rhythm_guide_clauses_check)
foreach(_part delay budget merge apart regions lag package)
    add_test(NAME core.rhythm_guide_clauses_${_part} COMMAND mg_core_tests rhythm_guide_clauses_check ${_part})
    set_tests_properties(core.rhythm_guide_clauses_${_part} PROPERTIES PASS_REGULAR_EXPRESSION "rhythm_guide_clauses_check: OK" TIMEOUT 300)
endforeach()
