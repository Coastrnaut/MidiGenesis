# MG-539 First-run accessibility - evidence

Worktree agent run, 2026-12-01, on branch base 4ad4b279 plus the MG-539 working tree. Release build and the Qt-free
core preset; no Debug build. All results are automated (offscreen platform, key events only); no owner, Narrator or
participant result is claimed.

Files:
- `red-phase.log`: the new core check `shell_first_run_check` did not compile against the unchanged code (no
  `NextAction::altId/altLabel`, no `FirstSongFlow::playbackUnavailable/playbackIsUnavailable`). A first run of the
  GUI test after the core change failed 3 of 8 cases; two of them exposed real problems that are now fixed:
  - Space on a focused page button ran the window's Play/Pause shortcut instead of pressing the button (Listen and
    Save song could not be pressed with Space);
  - the keyboard guide was built before the window's key map existed and named File > Save instead of Ctrl+S.
- `test_first_run_accessibility.txt`: 8/8.
  - Attached song workspace: focus starts in the description on a first run; typed description, Ctrl+Enter, song
    created offline, Tab reaches Listen, Open in Edit and Save song, Ctrl+S reports the committed version; pointer
    events 0; nothing played; no network object.
  - Unattached song: Ctrl+keypad Enter creates; Ctrl+S with a cancelled dialog writes nothing; a failing path is
    reported in text and the song stays; Save song (Space) writes the file, which loads back with the same notes;
    pointer events 0.
  - Listening optional: with every track muted Listen does not start playback; the page says "Playback did not start
    (...)", stays at Created and makes Open in Edit primary, which opens the Edit workspace.
  - Refusals: Ctrl+Enter on an empty description starts nothing; Enter types a line break; Tab and Shift+Tab leave
    the description (no keyboard trap).
  - A stored workspace choice keeps its focus (not a first run).
  - The guide names Ctrl+Enter, the live Save key and the live keyboard-reference key; a rebinding changes the guide;
    Ctrl+Return/Ctrl+Enter are not window commands.
- `ctest-release-targeted.log`: 33/33 (text size, reduced motion, alerts, shortcut help, system prefs, first run, Simple mode, keyboard map, focus traversal, naming, command
  palette, studio, DPI scaling x4, notifications, project header, document workspace, core shell checks).
- `ctest-governance-docs-ux.log`: 62/62, including `ux.inventory_drift` (regenerated: the save dialog is now opened
  from `MainWindow::askSavePath`) and `ux.usability_baseline` (re-recorded with `--runs 10`: probe J1-F5 now finds a
  status-bar message after a cancelled save dialog; step counts unchanged).
- `build-release.log`, `core-configure.log`, `core-build-debug.log`, `ctest-core-debug.log`: builds clean (/W4 /WX);
  core results in the log.

Changes:
- `include/midigenesis/shell/simple.h`, `src/shell/simple.cpp` (Qt-free): alternative next action, playback did not
  start state with its reason, keyboard guide model, first-run rule.
- `src/gui/simple_compose_page.*`: keyboard guide label, Ctrl+Enter in the description, Open in Edit / Try listening
  again button, Save song button (File > Save), Space presses the focused page button, polite announcement of state
  changes without moving focus, "Saved to <file>" text, first-run focus.
- `src/gui/studio_shell.cpp`: first run (no stored workspace) focuses the description; guide refreshed after the key
  map is built.
- `src/gui/mainwindow.*`: `saveCommand()` (attached: stores pending edits and names the committed version instead of
  opening a file dialog; unattached: file dialog; a cancelled dialog is reported), `setSavePathProvider` test seam for
  the dialog only.
- Docs: keyboard.md (first-song keyboard path), capability map (3 new controls), UX inventory, usability baseline,
  research note and sources S780..S782.

Plan deviation (convergence T016): Ctrl+Enter is handled by an event filter on the description field rather than a
widget-scoped QShortcut; the key scope (the description only) and behaviour are the same and are tested.

Rebased run: after the lead merged MG-530 and MG-535..538 into main, this work was re-applied on main 7198360f plus
the host-independent test commit; Release rebuilt, inventory and usability baseline regenerated, targeted 33/33,
governance/docs/ux 62/62, core results in `ctest-core-debug.log`.

Limitations and owner-pending items (not run, not claimed):
- Owner keyboard-only and Narrator pass of the first-song journey (MG-315 W7, A4, A5; MG-540).
- The native Windows save dialog itself (replaced by the injected path provider in tests).
- Real audio-device failure; the test uses muted tracks, a real reason for playback not to start.
- Space-to-press is applied to the Compose page buttons; the window-wide audit is MG-541.
