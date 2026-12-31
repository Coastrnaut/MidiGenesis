# Quickstart: MG-4538

1. Build `test_real_validation_authz` and `test_real_song_production`.
2. `ctest -R "^(test_real_validation_authz|test_real_song_production|test_real_validation_connect|test_real_validation_budget|test_real_validation_cli|test_mg2519_finish_offline|test_provider_smoke)$"`; all pass.
   `test_real_validation_connect` writes and removes invented keys under a test name in the Windows credential store.
3. Apply each planted fault of tasks.md in turn; the named test is red; take it out again.

Never start the tool without `--mock yes` for this check.
