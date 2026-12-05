# Round 6 registry-wide metric report engine and seed variance (MG-667, R6-005). Included from tests/CMakeLists.txt.
# core.r6_registry_report: Qt-free, every preset; count == registry size on every metric reference fixture and an empty
# song, unknown values null (never 0), and no host source under src/cli, src/cli_ws or src/mcp evaluates the whole
# registry outside the engine (planted negative self-check).
# core.r6_seed_variance: Qt-free, every preset; hand-computed statistics, fixed bootstrap settings, n bounds, no partial
# result on a failing realisation, byte-identical JSON. cli.r6_studio_analyze_seeds lives in tests/cli/CMakeLists.txt.
mg_test_program(mg_core_tests r6_registry_report_check core_standalone/r6_registry_report_check.cpp)
target_link_libraries(r6_registry_report_check PRIVATE mg_core)
mg_apply_flags(r6_registry_report_check)
add_test(NAME core.r6_registry_report COMMAND mg_core_tests r6_registry_report_check "${PROJECT_SOURCE_DIR}"
         "${CMAKE_CURRENT_BINARY_DIR}/r6_registry_report")
set_tests_properties(core.r6_registry_report PROPERTIES PASS_REGULAR_EXPRESSION "r6_registry_report_check: OK")

mg_test_program(mg_core_tests r6_seed_variance_check core_standalone/r6_seed_variance_check.cpp)
target_link_libraries(r6_seed_variance_check PRIVATE mg_core)
mg_apply_flags(r6_seed_variance_check)
add_test(NAME core.r6_seed_variance COMMAND mg_core_tests r6_seed_variance_check)
set_tests_properties(core.r6_seed_variance PROPERTIES PASS_REGULAR_EXPRESSION "r6_seed_variance_check: OK")
