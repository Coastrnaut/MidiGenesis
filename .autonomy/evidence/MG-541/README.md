# MG-541 Accessibility gate - evidence

Worktree agent run, 2026-12-01, on the branch after 089bb2bb (MG-540). Release build and the Qt-free core preset; no
Debug build. Automated results only (offscreen platform, pinned system preferences); the owner accessibility
walkthrough (MG-540 NR1..NR5, HC1..HC3; MG-315 A3..A6, A8) is owner-only real validation and is pending.

Files:
- `red-phase.log`: the gate test with a stub guard: 0 traps and 0 naming defects in both shells, but Space did not
  reach 67 of 67 buttons in the classic window and 27 of 29 in the first Studio 2.0 scan (only the two Compose-page
  buttons covered by MG-539's page filter worked). The first claims-checker run flagged quoted examples in the MG-540
  spec (mentions, not claims); the checker now treats short quoted phrases in Markdown as mentions (self-test case).
- `test_accessibility_gate.txt`: 6/6.
  - classic: 171 controls, 0 traps, 67 buttons, 0 without Space, 0 naming defects;
  - Studio 2.0 (both levels, five pages each, visible tabbed docks raised): 205 controls, 0 traps, 80 buttons, 0
    without Space, 0 naming defects;
  - Space from a non-button still runs Play/Pause; the window itself does not take Space;
  - light, dark, high contrast: 32 cue states each, 0 colour-only pairs; 20 contrast rows each, 0 failing;
  - guard unit checks: only an enabled, focused button and plain Space/Select.
- `ctest-release-full.log`: full Release suite 763/763 (the guard changes key routing application-wide).
- `build-release.log`, `core-configure.log`, `core-build-debug.log`, `ctest-core-debug.log`: builds clean; core
  results in the log.

Changes:
- `src/gui/button_space_guard.*`: application event filter installed by each studio window; accepts the Space
  shortcut override for a focused, enabled button. The MG-539 Compose-page filter is removed (one authority).
- `tests/gui/test_accessibility_gate.cpp` (RUN_SERIAL), `scripts/accessibility_claims_check.py` (+ `--self-test`),
  CTest `governance.accessibility_claims` and `_negative`.
- `docs/round3/ux/accessibility-gate.md` (gate report), keyboard.md (Space on buttons), MG-540 limitation L1 resolved,
  research note, source S785.

Limitations (not run, not claimed): Narrator and high-contrast owner walkthroughs; FastPass; native file dialogs;
the studio does not follow Windows contrast themes by itself.
