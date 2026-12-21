# Quickstart (MG-2826)

Build `mg_core_tests` and `test_real_validation_role_outcomes`; run
`ctest -R "^(core\.role_run_report|core\.role_fallback_outcomes|qt\..*real_validation_role_outcomes.*)$"`. Expected: all pass; the core check
prints the bass line `bass: truncated, fallback used` and `role_run_report_check: OK`.
