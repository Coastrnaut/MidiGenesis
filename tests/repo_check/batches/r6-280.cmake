# Batch R6-280 (MG-862): metric validity table, role toolsets doc and DAW report comparers; parity record
# tests/repo_check/parity/r6-280.json (full lines in .autonomy/evidence/MG-862/parity.md).
# MG-646 (R6-006): docs/lab/engineering/rounds/round6/metric-validity.md equals the table rendered from
# docs/metrics/metric-registry.json, every validity card is complete, seven planted self-checks (was
# scripts/metric_validity_table.py).
mg_add_repo_check(NAME governance.r6_metric_validity_table CHECK metric-validity-table ARGS check
    PASS_REGULAR_EXPRESSION "metric validity table: OK")
set_tests_properties(governance.r6_metric_validity_table PROPERTIES TIMEOUT 120)
