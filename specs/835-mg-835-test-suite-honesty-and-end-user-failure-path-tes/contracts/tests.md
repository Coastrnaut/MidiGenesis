# Contract: MG-835 tests

| Test | Command | Final line (the test is judged by its exit code; no pass pattern) |
|---|---|---|
| cli.r6_exit_codes_exact | cmake -P tests/r6/end_user_paths/exit_codes.cmake | `r6_exit_codes_exact: OK cases=9 planted=1` |
| governance.r6_test_honesty | cmake -P tests/r6/end_user_paths/test_honesty.cmake | `test honesty: OK tests=N reasons=R` |
| gui.r6_end_user_failure_paths | mg_studio_tests test_r6_end_user_failure_paths (offscreen, timeout 300) | Qt Test totals, 0 failed |
| cli.r6_end_user_failure_paths | cmake -P tests/r6/end_user_paths/end_user_cli.cmake | `r6_end_user_failure_paths: OK` |

Converted (names kept): cli.usage_exit_code (2), cli.bad_preset (5), cli.missing_file (3),
cli.generate_strategy_unknown_id (5), cli.generate_strategy_unknown_role (5), cli.generate_strategy_malformed (5),
cli.campaign_resume_missing (3), cli.midi_export_usage (2), cli.midi_export_missing_input (4); final line
`expect_exit: OK <code>`; exit code checked, no pass pattern.

`mg_repo_check test-honesty --ctest-json FILE [--reasons FILE]`: defects `DEFECT <file>:<line> <text>`, exit 1.
