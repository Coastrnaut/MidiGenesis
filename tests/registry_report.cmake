# Registry-wide metric report engine and seed variance (MG-667). Included from tests/CMakeLists.txt.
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

# MG-2309 (extends MG-085, source R8-036) backlog.r8_036.ac01: between-seed and between-plan fingerprint distances on planted
# songs; backlog.r8_036.ac01_planted: five planted faults rejected by the same validator. Qt-free, no provider.
# backlog.r8_036.ac01_cli (tests/cli/CMakeLists.txt) runs the validator on the real answer (mode file).
mg_test_program(mg_core_tests seed_plan_distance_check core_standalone/seed_plan_distance_check.cpp)
target_link_libraries(seed_plan_distance_check PRIVATE mg_core)
mg_apply_flags(seed_plan_distance_check)
add_test(NAME backlog.r8_036.ac01 COMMAND mg_core_tests seed_plan_distance_check ac01)
set_tests_properties(backlog.r8_036.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "seed_plan_distance_check ac01: OK")
add_test(NAME backlog.r8_036.ac01_planted COMMAND mg_core_tests seed_plan_distance_check planted)
set_tests_properties(backlog.r8_036.ac01_planted PROPERTIES PASS_REGULAR_EXPRESSION "seed_plan_distance_check planted: OK [(]5 rejected[)]")

# MG-2630 (extends MG-667) backlog.r8_357.ac01: the seed-aware comparison and the sample statement of the single-sample
# comparison reports (MCP evaluate.compare through the tool registry, the evaluate_compare role tool, MG-502);
# backlog.r8_357.ac02: the per-leap response report. Qt-free, no provider.
mg_test_program(mg_core_tests seed_comparison_check core_standalone/seed_comparison_check.cpp)
target_link_libraries(seed_comparison_check PRIVATE mg_mcp)
mg_apply_flags(seed_comparison_check)
add_test(NAME backlog.r8_357.ac01 COMMAND mg_core_tests seed_comparison_check)
set_tests_properties(backlog.r8_357.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "seed_comparison_check: OK" TIMEOUT 300)
mg_test_program(mg_core_tests leap_response_check core_standalone/leap_response_check.cpp)
target_link_libraries(leap_response_check PRIVATE mg_core)
mg_apply_flags(leap_response_check)
add_test(NAME backlog.r8_357.ac02 COMMAND mg_core_tests leap_response_check)
set_tests_properties(backlog.r8_357.ac02 PROPERTIES PASS_REGULAR_EXPRESSION "leap_response_check: OK" TIMEOUT 300)
