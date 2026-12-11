# MG-1063 (Round 8 F18-a): rhythm guide, guided bass bi_kick_guided/1, swing, kick/bass relationship and the opt-in
# coordinated song route with the default-route parity pins. Qt-free; links only mg_core. Included from
# tests/CMakeLists.txt.

mg_test_program(mg_core_tests rhythm_guide_check core_standalone/rhythm_guide_check.cpp)
target_link_libraries(rhythm_guide_check PRIVATE mg_core)
mg_apply_flags(rhythm_guide_check)
add_test(NAME core.rhythm_guide COMMAND mg_core_tests rhythm_guide_check)
set_tests_properties(core.rhythm_guide PROPERTIES PASS_REGULAR_EXPRESSION "rhythm_guide_check: OK" TIMEOUT 300)
