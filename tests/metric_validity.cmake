# Per-metric validity record (MG-646). Included from tests/CMakeLists.txt.
# core.r6_metric_validity: Qt-free, every preset; every registered metric has a complete validity card, only the five
# X6 known-groups passes are `checked` (citing docs/lab/paper/experiments.md X6), with negative self-checks.
mg_test_program(mg_core_tests r6_metric_validity_check core_standalone/r6_metric_validity_check.cpp)
target_link_libraries(r6_metric_validity_check PRIVATE mg_core)
mg_apply_flags(r6_metric_validity_check)
add_test(NAME core.r6_metric_validity COMMAND mg_core_tests r6_metric_validity_check)
set_tests_properties(core.r6_metric_validity PROPERTIES PASS_REGULAR_EXPRESSION "r6_metric_validity_check: OK")
# The committed table is compared by `mg_repo_check metric-validity-table check` (MG-862), by hand: its test
# governance.r6_metric_validity_table is not registered since cf1b87619f.
