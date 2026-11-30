# MG-483 Provider profile IDs - evidence

Worktree agent run, 2026-11-30, on top of MG-482 (commit c31d5f1) with main merged. The predecessor chain MG-481
(pending), MG-482 and MG-483 was moved forward as P0 provider-pipeline work (autocreator.md section 7); the divergence
is recorded in the spec and plan.

- `red-phase-build.log`: `test_provider_profile` failed to compile (C1083, `midigenesis/ai/provider_profile.h`
  missing) before the contract existed in the tree. The implementation had been drafted in the scratchpad and was
  copied in only after this red build.
- `configure.log`, `build-release.log`: Release build (/W4 /WX). Debug is not built in worktrees (lead rule of
  2026-11-30).
- `ctest-release-targeted.log`: `test_provider_profile` (core contract), `test_provider_profiles_store` (settings
  adapter), `test_provider_panel` (with the new restart and no-secret check), `core.provider_routing`, and the provider
  factory, entry-point, studio, key-file-panel, composer-session and governance architecture/research regressions:
  15/15 passed. The first run had 1 failure: a model id starting with `/` was reported as `profile.model` instead of
  `profile.secret`. It was fixed to match the plan (analysis finding A1) and rerun.
- `core-configure.log`, `core-build-debug.log`, `ctest-core-debug.log`: Qt-free core preset; `core.provider_routing`
  runs there too (28/28 core tests).
- `research-check.log`: sources S404 and S405 added, and S403 now also informs MG-483.

Nothing was contacted. Profiles are computed from settings only. Fake keys contain FAKE.

Known limitation (convergence T012): every complete provider choice saved in the Models panel (for example, a model
id later changed to another) stays in the per-user registry. That is intended, since a profile names one exact
configuration and older songs may still refer to it. The registry is bounded at 256 profiles, and there is no UI to
remove entries yet (provider routing UI, MG-485+).
