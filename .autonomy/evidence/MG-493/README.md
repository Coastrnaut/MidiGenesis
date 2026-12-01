# MG-493 Provider failover policy - evidence

Worktree agent run, 2026-11-30, on top of the MG-492 commit. Light-check policy: no Debug build or Debug tests here.

- `configure-red.log`, `red-phase-build.log`: `failover_policy_core_check` failed to link (LNK2019 for
  `decideFailover`, the choice names and every `ProviderPauseLog` member). The tests and headers were written before
  `src/ai/failover_policy.cpp` and `src/workspace/provider_pause.cpp` existed.
- `configure.log` is the configure of the red phase. `build-release.log` is the whole-tree Release build, /W4 /WX,
  -j 16, 0 warnings.
- `ctest-release-targeted.log`: 37/37 - new `core.failover_policy_standalone`; `test_provider_factory` with
  `failoverPolicyPausesLimits` (429, 529 and 402 through the full chain with two fake key-file accounts and MG-176
  retries configured: one adapter call, the active account unchanged, one pending pause; 401 still switches to the
  second key-file account); `test_provider_budget_sqlite` with `pendingPauseSurvivesRestart`; the MG-485..492 suites,
  workspace suites, entry points and governance checks.
- `ctest-governance-docs.log`: `^(governance|docs)\.` 44/44.
- `core-configure.log`, `core-build.log`, `core-ctest.log`: Qt-free core preset (Debug), 0 warnings, 13/13.
- `research-check.log`, `arch-check.log`, `workspace-access-check.log`: script runs (exit 0).
- User-profile path prefixes in the logs were replaced with `%USERPROFILE%`.

All provider behaviour here comes from scripted mock adapters with fake keys that contain FAKE. No real provider was
contacted.
