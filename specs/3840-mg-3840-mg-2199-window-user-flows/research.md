# Research: MG-3840 window user flows

## R1 Shell for the flows
- Decision: classic `MainWindow` built in code (no `shell` option). Rationale: View > Panels' 12 commands target the
  classic docks; Studio 2.0 redirects are covered by test_panels_tab. Tools/Edit/Transport actions are the same QActions.

## R2 Modal register planner
- Decision: queue a `QTimer::singleShot` step before triggering `actionRegisterPlanner`; the step finds the active
  `RegisterPlannerDialog`, records rows and summary, applies the proposal and closes the dialog. If no dialog appears
  within 5 s the step records "planner did not open" and a guard timer closes any modal widget, so the test fails
  rather than hangs.

## R3 Missing FluidSynth and SoundFont
- Decision: write the settings ini keys that the instrument preview reads (library path, SoundFont path, source =
  fluidsynth) to non-existent files before the window is built, then trigger `actionPlay`. Keys are read from the panel's
  own line edits after construction if the ini key names differ (set the line edits and call `applyBackendSettings`,
  as test_instrument_preview does) — the second path is used, it needs no knowledge of ini key names.

## R4 Candidate in a window workspace
- Decision: `Options::workspaceDir` = temp folder; seed the song through the window's document; store a candidate with
  `orch::storeIngestedCandidate` on `doc->workspaceService()` exactly as test_candidate_decisions_panel does; trigger
  `actionCandidateDecisions`; use the returned panel's preview/accept hooks.

## R5 Missing runtime on Windows
- Measured 2026-12-21 with the slot build: a copied `midigenesis_studio.exe` with `qt.conf` (Prefix=., Plugins=plugins,
  empty folder) and `QT_FORCE_STDERR_LOGGING=1` prints `qt.qpa.plugin: Could not find the Qt platform plugin "offscreen"`;
  started from a plain shell (no error mode) it did not end within 30 s (abort report). The test runner sets
  `SEM_NOGPFAULTERRORBOX | SEM_FAILCRITICALERRORS` (mg_headless.h), which the child inherits, so the abort and the
  missing-DLL loader error end the child without a dialog; the 30 s bound and kill of its own child remain as backstop.
  If the platform-plugin case still does not end within the bound under the runner, that case is reported as a
  finding and the test keeps the DLL case only.

## R6 W7-01 and W7-117
- See the spec's scope finding: both need a product change or GL hardware; kept open, proposed as splits.

## R-impl File names outside the tests/gui glob (implement)
- Decision: the two test sources are named `window_user_flows_test.cpp` and `studio_missing_runtime_test.cpp`.
- Rationale: tests/qt/CMakeLists.txt registers every `tests/gui/test_*.cpp` as its own CTest named after the file, which
  would clash with the `gui.*` names the user-flows table uses and register the Windows-only test on every platform.

## R-impl2 The plugin case stops at a message box (implement, measured 2026-12-21)
- Finding: the copy with an empty plugin folder printed `Could not find the Qt platform plugin "offscreen"` and then
  waited (killed at 30 s, exit 0xf291) even with the runner's error mode, because a GUI-subsystem program's abort shows
  a message box. The flow check accepts "named the plugin, then ended non-zero or stopped at its error box"; the
  missing-DLL case still must end on its own (0xc0000135 measured).
