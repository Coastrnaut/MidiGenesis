# Round 8 MG-1083e (slice e of MG-1083; round8/mg-1083efh-famd): parity coverage record of the stats.py functions the
# tests/r6/stats oracle tests call (they stay Python under lead rule T4 until governance.r6_stats_parity covers every
# method). One batch file per feature, globbed by tests/repo_check/CMakeLists.txt.
mg_add_repo_check(NAME governance.r8_stats_oracle_coverage CHECK stats-oracle-coverage
    PASS_REGULAR_EXPRESSION "stats oracle coverage: OK")
mg_add_repo_check(NAME governance.r8_stats_oracle_coverage_selftest CHECK stats-oracle-coverage ARGS --self-test
    PASS_REGULAR_EXPRESSION "stats-oracle-coverage self-test: OK")
