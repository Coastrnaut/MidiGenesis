# MG-597 evidence notes (agent worktree, 2026-12-02)

Offscreen Qt platform; no provider contacted; no timing benchmark run; host shared with other worktree builds.

## Red phase

`red-phase.txt`: `test_panels_tab` written first and linked against the MG-596 seam (header only, `showTopTab` a stub):
six unresolved PanelsTab symbols. After the implementation the suite passed 12/12 on its first run.

## Intended changes outside the new files

- `tests/tools/task_harness/journey_helpers.h`: the usability harness stepped AI composer tabs with Ctrl+Tab on the tab
  widget. Ctrl+Tab is now the window's Studio/Panels switch (owner decision 2026-12-02), so the harness steps the focused
  tab row with Left/Right (still keyboard only, each press counted). Found by `usability.task_success_smoke` (guided,
  collaborative and autonomous journeys failed with "tab not shown" before the change).
- `StudioShell::captureViewSession`: while the Panels tab is in front the Studio docks are hidden, so the song's saved
  view (MG-404) records the inspector state of the Studio tab, not the temporarily hidden dock.
- `MainWindow::showPanel` and the instrument preview, instrument browser, track mixer and composer workbench commands
  first bring the Studio tab to the front and return a panel held in the Panels tab (opened from its page).

## Known main-side failures not caused here

`test_session_view_restore` (MG-586 recent songs store paths) and `test_text_scale` (classic status bar at 200 % text)
fail the same way as in the MG-596 run; see `.autonomy/evidence/MG-596/notes.md`.
