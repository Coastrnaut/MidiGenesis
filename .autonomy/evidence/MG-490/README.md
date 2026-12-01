# MG-490 Audit persistence - evidence

Worktree agent run, 2026-11-30, on top of the MG-485 commit. Light-check policy: no Debug build or Debug tests here.

- `configure-red.log`, `red-phase-build.log`: `provider_audit_core_check` failed to link (LNK2019 for the audit log,
  `auditEntryFromExchange` and the decorator). The tests, migration 0003 and the storage-port additions were in place.
  `src/workspace/provider_audit.cpp` had been drafted alongside the tests, so it was moved out of the tree for this red
  build and restored afterwards. An earlier red attempt failed to compile because of a test bug (`(*all)[i]` on a
  Result); the test was fixed before the red log above was recorded.
- `configure.log`, `build-release.log`: Release build of the whole tree, /W4 /WX, -j 16, 0 warnings.
- `ctest-release-targeted.log`: 22/22 - new `core.provider_audit_standalone` and `test_provider_audit_sqlite`, the
  MG-485 suites, the schema, identity, service, writer and SQLite adapter suites with both Python oracles (three
  migrations), the factory and entry-point suites, and the architecture, workspace-access and research checks.
- `ctest-governance-docs.log`: `^(governance|docs)\.` 44/44.
- `core-configure.log`, `core-build.log`, `core-ctest.log`: Qt-free core preset (Debug), 0 warnings, 11/11
  workspace and provider tests.
- `research-check.log`, `arch-check.log`, `workspace-access-check.log`: script runs (exit 0).
- User-profile path prefixes in the logs were replaced with `%USERPROFILE%`.

Mock providers only. The candidate link is checked against candidate rows inserted with raw SQL in the test, because
candidate creation arrives with MG-363.
