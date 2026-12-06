# Quickstart: MG-835

1. Build (agent preset through the build token).
2. `ctest --preset agent-ninja-release -N -R "^(governance\.r6_test_honesty|cli\.r6_exit_codes_exact|gui\.r6_end_user_failure_paths|cli\.r6_end_user_failure_paths)"` -> 4 tests.
3. Run them and the converted tests: `-R "^(cli\.(usage_exit_code|bad_preset|missing_file|generate_strategy_|campaign_resume_missing|midi_export_usage|midi_export_missing_input))"`.
4. Planted runs: `MG_R6_PLANT=no_undo mg_studio_tests test_r6_end_user_failure_paths` must fail; `cmake -DPLANT=sysex -P end_user_cli.cmake ...` must fail.
