# MG-399 Dock consolidation: evidence

Tests: core.shell_consolidation (table integrity, catalog, duplicate decisions); core.shell_layout (21-panel catalog, version 399); test_dock_consolidation (same widget objects in the merged tabs; old docks never visible over 10 workspace/level combinations; 4 commands open the matching tab with focus inside; showPanel redirect; parity of hidden account/key-file controls with fake keys; look-alikes visible; classic unchanged; no network object).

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
