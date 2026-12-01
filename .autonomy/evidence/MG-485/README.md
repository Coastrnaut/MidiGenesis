# MG-485 Provider budget ledger - evidence

Worktree agent run, 2026-11-30. Base revision 2ef1df2 (main after the MG-486..489 merge, merged into the branch after
the spec was written). Light-check policy of 2026-11-30: no Debug build or Debug tests in the worktree.

- `red-phase-build.log`: `provider_budget_core_check` failed to link (LNK2019 for every ledger, port and decorator
  symbol) after the tests, the storage port additions and migration 0002 were written and before
  `src/workspace/provider_budget.cpp` existed.
- `configure.log`, `build-release.log`: Release build of the whole tree, /W4 /WX, -j 16, 0 warnings.
- `ctest-release-targeted.log`: 20/20 - new `core.provider_budget_standalone` and `test_provider_budget_sqlite`; the
  schema, identity, service, writer and SQLite adapter suites and both Python oracles (now multi-migration); the
  factory and entry-point suites; architecture, workspace-access and research governance checks.
- `ctest-governance-docs.log`: `^(governance|docs)\.` 44/44 on the Release build.
- `core-configure.log`, `core-build.log`, `core-ctest.log`: Qt-free core preset (Debug), 0 warnings; 8/8 workspace and
  provider-budget tests.
- `research-check.log`, `arch-check.log`, `workspace-access-check.log`: script runs on the final tree (all exit 0).
- User-profile path prefixes in the logs were replaced with `%USERPROFILE%` (repository hygiene).

Facts observed in these runs: 8 threads x 13 tries against a 25-request session limit admitted exactly 25; four
threads with their own SQLite store handles against a 12-request limit admitted exactly 12. These are test outcomes on
this host with mock providers only; no real provider was contacted.

Migration numbering agreed with the lead: 0002_provider_budget (this feature), 0003_provider_audit (MG-490),
0004_provider_transcripts (MG-491); the durability work starts at 0005.
