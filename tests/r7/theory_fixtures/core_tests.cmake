# Round 7 group G5a (MG-924..MG-926): Qt-free checks of the C++ theory fixture generator, included from
# tests/core/CMakeLists.txt. Inputs: the committed MG-725 fixtures (tests/r6/theory/fixtures, fixtures-v2) and the
# frozen definitions; never registered evaluation inputs or out/r6-holdout.
set(_mg_g5a_dir "${CMAKE_CURRENT_LIST_DIR}")
# MG-924: core.r7_theory_fixtures_v1 (dev files byte-identical, test groups and set hash equal the manifest, planted).
mg_test_program(mg_core_tests r7_theory_fixtures_v1_check "${_mg_g5a_dir}/r7_theory_fixtures_v1_check.cpp")
target_link_libraries(r7_theory_fixtures_v1_check PRIVATE mg_core)
mg_apply_flags(r7_theory_fixtures_v1_check)
add_test(NAME core.r7_theory_fixtures_v1 COMMAND mg_core_tests r7_theory_fixtures_v1_check
    "${PROJECT_SOURCE_DIR}/tests/r6/theory/fixtures"
    "${PROJECT_SOURCE_DIR}/docs/lab/engineering/rounds/round6/contracts/theory-definitions.md")
set_tests_properties(core.r7_theory_fixtures_v1 PROPERTIES PASS_REGULAR_EXPRESSION "r7_theory_fixtures_v1_check: OK" TIMEOUT 900)
# MG-925: core.r7_theory_fixtures_v2 (the 317 files of tests/r6/theory/fixtures-v2 byte-identical, repeatable, planted).
mg_test_program(mg_core_tests r7_theory_fixtures_v2_check "${_mg_g5a_dir}/r7_theory_fixtures_v2_check.cpp")
target_link_libraries(r7_theory_fixtures_v2_check PRIVATE mg_core)
mg_apply_flags(r7_theory_fixtures_v2_check)
add_test(NAME core.r7_theory_fixtures_v2 COMMAND mg_core_tests r7_theory_fixtures_v2_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r7_theory_fixtures_v2 PROPERTIES PASS_REGULAR_EXPRESSION "r7_theory_fixtures_v2_check: OK" TIMEOUT 300)
# MG-926: core.r7_theory_fixtures_check (check passes, planted byte reason, both self tests, definitions,
# write-manifest byte-identical to the committed manifest and dev files).
mg_test_program(mg_core_tests r7_theory_fixtures_check "${_mg_g5a_dir}/r7_theory_fixtures_check.cpp")
target_link_libraries(r7_theory_fixtures_check PRIVATE mg_core)
mg_apply_flags(r7_theory_fixtures_check)
add_test(NAME core.r7_theory_fixtures_check COMMAND mg_core_tests r7_theory_fixtures_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r7_theory_fixtures_check PROPERTIES PASS_REGULAR_EXPRESSION "r7_theory_fixtures_check: OK" TIMEOUT 900)
