# Round 6 per-metric validity record (MG-646, R6-006). Included from tests/CMakeLists.txt.
# core.r6_metric_validity: Qt-free, every preset; every registered metric has a complete validity card, only the five
# X6 known-groups passes are `checked` (citing docs/lab/paper/experiments.md X6), with negative self-checks.
mg_test_program(mg_core_tests r6_metric_validity_check core_standalone/r6_metric_validity_check.cpp)
target_link_libraries(r6_metric_validity_check PRIVATE mg_core)
mg_apply_flags(r6_metric_validity_check)
add_test(NAME core.r6_metric_validity COMMAND mg_core_tests r6_metric_validity_check)
set_tests_properties(core.r6_metric_validity PROPERTIES PASS_REGULAR_EXPRESSION "r6_metric_validity_check: OK")
# governance.r6_metric_validity_table: docs/lab/engineering/rounds/round6/metric-validity.md equals the table rendered
# from docs/metrics/metric-registry.json (kept equal to the registry by core.metric_baseline); negative self-checks.
if(Python3_EXECUTABLE)
    add_test(NAME governance.r6_metric_validity_table COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/metric_validity_table.py" check)
    set_tests_properties(governance.r6_metric_validity_table PROPERTIES PASS_REGULAR_EXPRESSION "metric validity table: OK" TIMEOUT 120)
endif()
