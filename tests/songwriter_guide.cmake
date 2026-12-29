# MG-628 Songwriter guide in role prompts. Included from tests/CMakeLists.txt. The Qt-free check links only
# mg_core and runs in every preset including core-only (recording mock providers only); the A/B protocol checker is a
# mg_repo_check subcommand.

# Composed planner prompt pins (v1/v2 unchanged, v3 guide), role prompts v1/v2, excerpts, avoid list, size budgets.
mg_test_program(mg_core_tests songwriter_guide_check core_standalone/songwriter_guide_check.cpp)
target_link_libraries(songwriter_guide_check PRIVATE mg_core)
mg_apply_flags(songwriter_guide_check)
add_test(NAME core.songwriter_guide COMMAND mg_core_tests songwriter_guide_check)
set_tests_properties(core.songwriter_guide PROPERTIES PASS_REGULAR_EXPRESSION "songwriter_guide_check: OK" TIMEOUT 300)

# The A/B protocol check docs.songwriter_guide_ab_mg628 is not a CTest since 2026-12-15 (owner decision 96). By hand:
# mg_repo_check songwriter-guide-ab.
