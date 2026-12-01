# MG-527 Keyboard action map - evidence

Worktree agent run, 2026-11-30, on main 403f291. MG-526 and the playback phase MG-512..MG-526 are pending. The lead
moved MG-527..MG-529 ahead because they apply to the current studio window and carry into the new shell; the divergence
is recorded in the spec and plan. A concurrent agent owns the playback, instrument-preview and mixer files. This feature
changes only menu text, shortcuts and menu wiring in `src/gui/mainwindow.cpp`. Playback logic is untouched.

- `red-phase-build.log`: `test_keyboard_action_map` failed to compile with C1083 (`keymap.h` missing). The map was
  drafted in the scratchpad and copied in only after this red build.
- `configure.log`, `build-release.log`: Release build (/W4 /WX), 0 warnings. Debug is not built in worktrees (lead rule
  of 2026-11-30).
- `test_keyboard_action_map.txt`: the QtTest run, 13/13 (offscreen). It covers the four conflict kinds, reserved
  keys, 0 default conflicts, every critical command reachable, all 12 new panel commands driven through
  View > Panels with key events only (dock shown, raised and focused), shortcut and access-key execution, refusals
  (Ctrl+S names Save, Tab reserved, Alt+F opens File, unknown id), persistence across two windows with one settings file,
  4 corrupt stored entries skipped, the dialog, Enter on the track list, and the keyboard.md table equal to the live
  map.
- `ctest-release-targeted.log`: 77/77. It covers the new test, every GUI suite (studio, generator browser, provider entry
  points, composer, MGL, instrument preview, evaluation, provider studio and panels, consent, streaming),
  `studio.startup`, every `ux.*`, `design.*`, `research.*`, `governance.*`, `docs.*` and `policy.*` test. This includes
  `ux.inventory_drift` after regeneration and `ux.capability_map` with 20 new rows.
- `core-configure.log`, `core-build.log`, `core-ctest.log`: the Qt-free core preset. mg_core is unchanged.

Inventory after the change (docs/round3/ux/inventory.md): 0 docks without a menu action (baseline 12), 0 duplicate
mnemonics (baseline 1), 0 local shortcuts shadowing a menu mnemonic (baseline 1).

Limitations: a second window opened on the same settings file stands in for a process restart. Menus were driven on the
`offscreen` platform; a real Windows desktop, Narrator and keyboard layouts other than US were not exercised. Piano-roll
note creation and selection without a pointer stay with MG-530. Automation is not user research.
