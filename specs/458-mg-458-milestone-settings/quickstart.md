# Quickstart: MG-458 Milestone settings

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core\.run_policy|test_run_policy_panel" -j 16
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "core\.run_policy"
```

Expected: `run_policy_check: OK` (statements for each mode, main refusal, milestone rules, identical apply, future-only
staging, kept task restarted, no requests/moves/versions from apply, reload). `test_run_policy_panel` passes: offscreen
panel over SQLite; statements shown before apply equal the stored ones after reopen; status names kept tasks; read-only
disables apply; names and tab order.
