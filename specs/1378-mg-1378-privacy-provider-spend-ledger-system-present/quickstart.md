# Quickstart: MG-1378 validation

Offline only: planted run folders, the mock adapter (`--mock yes`) and planted prices; nothing is sent.

From the slot root, after the build agent has built `mg_core_tests` and `test_real_validation_dry_compare` (Release,
through the build token):

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.cap_0092\.|^core\.factory_run|^test_real_validation_(budget|plan_limit)$"
```

Expected:

- `backlog.cap_0092.ac01_per_song_reported_tokens_tagged` prints `factory_song_usage_check: OK` (two planted songs give
  the figures of spec Story 1; the planted assumed-reasoning record adds 0; an old run folder reads reasoning missing).
- `backlog.cap_0092.ac02_dry_bounds_vs_mock_usage` passes (dry-run bounds equal the test's integer count; the
  comparison lists every mock role request once, marks within/over/missing, refuses a mismatched and a non-mock run,
  and contains no charge key).
- Existing factory and dry-run tests unchanged and passing.

Contracts: [contracts/song-usage.md](contracts/song-usage.md), [contracts/dry-compare.md](contracts/dry-compare.md).
