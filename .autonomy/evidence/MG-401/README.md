# MG-401 Command palette: evidence

Tests: core.shell_palette (ranking table, alias table 40 commands / >30 terms keyed to known ids, 22 music-term queries in the top 3); test_command_palette (Ctrl+K in both shells; every window command listed; availability equals the action state over no song / song / undo available / read-only; keyboard-only run exactly once; unavailable command never runs; Escape restores focus; Home/End/Page keys).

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
