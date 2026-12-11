# Research: First-song task path audit (MG-1074)

## R1 Export writer for the Compose page
- **Decision**: call `MainWindow::exportProductionMidiTo(folder, title)` (the File > Export production MIDI command).
- **Rationale**: one writer for both routes (FR-002); it stages and renames into place, refuses an existing destination
  (`production.exists`) and leaves nothing behind on failure, so no new overwrite logic is needed.
- **Alternatives**: the bundle export (writes much more, asks to replace: wrong for a first song); the guided export
  assistant (many choices; stays the place for item selection).

## R2 How the flow exposes export without breaking existing tests
- **Decision**: keep `NextAction` and `statusText()` unchanged; add `FirstSongFlow::exportAvailable()` (true in Created
  and Listened, also when playback was unavailable) and a guide step `export` appended by `keyboardGuide`.
- **Rationale**: `core.shell_simple`, `test_simple_mode`, `test_first_run_accessibility`, the MG-553 harness and the
  MG-568 journey compare next actions and texts; adding a fact instead of a fourth action keeps them byte-identical.
  The guide text gains one sentence; tests that compare the guide are checked in the targeted run and updated only if
  they compare the full text.
- **Alternatives**: a new FlowState `Exported` (changes the exhaustive state table and every next-action test).

## R3 Folder choice in automated runs
- **Decision**: `SimpleComposePage::setExportFolderProvider(std::function<QString()>)`; default opens
  `QFileDialog::getExistingDirectory`. Empty string = cancelled.
- **Rationale**: same pattern as `MainWindow::setSavePathProvider` (MG-539) used by the keyboard journeys.

## R4 Interaction counting and the "before" count
- **Decision**: the test counts key presses/chords it sends (typing the description = 1). The "before" path is the
  menu route that still exists after the change: switch to the File menu with Alt+F, reach "Export production MIDI..."
  with arrow keys, Enter, folder provider. The test drives both routes on the same song and records both counts; the
  page route must be <= the menu route (SC-002). The recorded counts go to `tests/fixtures/r8/mg1074/task_paths.json`
  and the inventory.
- **Rationale**: measuring the old route live avoids keeping old code; the menu route is the one the page replaces.

## R5 Professional superset check
- **Decision**: before changing code, record the object names of every QAction with an objectName, every QDockWidget
  and every action shortcut of the Studio 2.0 window at the Professional level into
  `tests/fixtures/r8/mg1074/professional_surface_before.txt` (sorted). The test rebuilds the list and requires it to be
  a superset.
- **Rationale**: SC-003 must be checked against a frozen list, not against itself.

## R6 Outbound connections
- **Decision**: reuse the existing offline guard pattern of the GUI tests (count requests made through
  `QNetworkAccessManager` instances created during the run, plus `MainWindow` provider state stays "not contacted");
  assert 0.
- **Rationale**: FR-004; the same evidence form as the MG-568 journey.

## R7 Redundant-step audit method
- **Decision**: inventory per path (start screen, quick-start wizard, Simple Compose, level switch), each step with
  action, control/key, required/optional and disposition. A step is "redundant" only when another step on the same
  path already achieves its effect, or a page control replaces a workspace switch plus a menu walk. Removal is limited
  to the Simple level and the Compose page; an empty removal list is valid.
- **Rationale**: traceable removal (US2) without risking professional controls (US3).
