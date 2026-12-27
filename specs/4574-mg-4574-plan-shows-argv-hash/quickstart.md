# Quickstart: check MG-4574 (offline)

1. `ctest --preset windows-msvc-release -R "^(cli\.factory_plan_argv|cli\.factory_argv_mismatch|core\.factory_run)$"`.
2. Expected: the plan shows an argv hash per cell; a changed effort gives another plan hash; one argument added after consent by the fake route's test-only change: 0 starts, `factory.argv_mismatch`.
3. Unchanged: the record's `argv_sha256` equals the planned one.
