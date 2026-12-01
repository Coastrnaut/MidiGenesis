# MG-462 Offline fallback choice: evidence

Worktree agent run, 2026-12-01. Mocks and scripted fixtures only; no real provider was contacted.

| File | What it shows |
|---|---|
| red-phase.log | `core.offline_fallback` failing against the stub (no offers): `offers->size() == 5` |
| configure.log, build-release.log | Release configure and build of the worktree (incremental after a full build), /W4 /WX |
| ctest-release.log, build-release-final.log, ctest-release-final.log | 82/82 targeted Release tests, then 22/22 after the access-key and capability-map fixes: the feature's two tests plus shell, dock consolidation, accessibility, focus, composer, resume routing, orchestration, governance and docs suites |
| core-configure.log, core-build-release.log, ctest-core-release.log | Qt-free core (Release, per the lead's 2026-12-01 rule) build and tests |
| source-revision.txt | base commit; the feature's changes are the commit that adds this folder |

Notes:
- `test_dock_consolidation` asserted exactly two AI composer tabs (MG-399); it now requires the Session and Workbench
  tabs first and allows later composer tabs (this feature adds "Offline fallback").
- The panel test runs offscreen; it is not a screen-reader walkthrough and not user research.
- Limitation: continuing offline changes which engine runs the task next; nothing here claims anything about the musical
  quality of the offline result.
- Personal profile paths in configure logs are replaced by <user-profile>.
