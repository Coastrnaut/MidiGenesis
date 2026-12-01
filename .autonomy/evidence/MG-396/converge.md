# /speckit-converge MG-396 (2026-12-01)

Outcome: converged (tasks.md unchanged by converge).

Checked: FR-001..FR-007, SC-001..SC-004, US1..US4, edge cases, plan decisions (Qt-free readout, header bar outside
the pages, dispatcher commands, shared playhead), constitution II, V, VI.

- FR-001: GlobalTransportBar in `shellHeader`, not under `workspacePages`; every control has a spoken name
  (oneBarInTheHeader).
- FR-002/SC-003: actionPlay/actionStop dispatcher commands in both shells (menu, keys and buttons log the same id);
  actionTransportToStart and actionTransportLoop (Ctrl+L) in the Studio 2.0 Transport menu.
- FR-003/SC-001: survivesWorkspaceAndLevelChanges: 12 switches while playing, same bar, playing, non-decreasing
  position; Stop in Arrange is stop in Compose.
- FR-004/SC-002: core.shell_transport (2,000 random positions vs a tick-stepping reference); readoutMatchesTheSong
  compares the bar's labels with the core function at five positions.
- FR-005/FR-006: seek disabled and loop refused (`shell.transport.not_loaded`) before loading; loop of the whole song
  rounded to whole bars and then clamped to the loaded audio's duration (the render ends with the last sound); loop of
  a classic-timeline bar selection exact; toggles off.
- FR-007: nothingPlaysByItself (switches and an edit never start playback).
- SC-004: full Release ctest 624/624 (full-release-ctest.log), including test_studio, test_track_mixer,
  test_instrument_preview, test_key_audition and the classic usability baseline.

Note for the reviewer: the whole-song loop end is the bar-rounded end clamped to the loaded duration; the readout then
shows the actual loop range.

Findings: 0 missing, 0 partial, 0 contradicts, 0 unrequested.
