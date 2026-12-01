# MG-397 Global project header: evidence

Tests: core.shell_header (14-row contract table, 200 random save-tracker sequences, drafts, provider badges, elision); test_project_header (8 cases: header above the tabs; 5 committed edits show the stored head; pending edit not stored by the header; sticky failure with Retry; read-only second window; legacy never numbered; Models panel provider shown; no network object).

Also fixed: the MG-394 Simple page called revisionToken() on every refresh, which stored pending edits at once and defeated the 500 ms autosave pause; it now reads the committed head and never calls unsaved work saved.

## Verification (this host, 2026-12-01; worktree branch on top of main 8cb41434)

- Red phase: `red-phase-build.log` - the feature's Qt-free check failed to link (unresolved symbols) before the
  implementation file existed.
- Release build: `../MG-401/build-release-9.log` (MSBuild, /W4 /WX, 0 warnings, 0 errors) - one build of the branch
  tip containing MG-397..MG-401; intermediate commits were not built separately.
- Targeted and regression ctest (Release, -j 16, GUI suites RUN_SERIAL): `../MG-401/ctest-regression-final.log` -
  100% of 106 tests passed (core.shell_*, the five new Qt suites, shell/keyboard/focus/naming/studio/provider/
  composer/track manager/region lock regressions, ux.*, governance.*, docs.*, research checks).
- Qt-free core build and core checks: `../MG-401/core-build-debug.log`, `../MG-401/ctest-core.log` (321/321 passed, 0 warnings).
- Debug build and full gate: not run here (lead gate, owner speed rules 2026-11-30).

Automated evidence only (offscreen Qt platform). No usability, human or screen-reader observation is claimed; no
provider was contacted.
