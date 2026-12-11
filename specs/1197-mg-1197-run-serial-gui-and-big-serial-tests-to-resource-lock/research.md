# Research: MG-1197

## R1 What do the studio-window tests share across processes?
- Decision: one lock `qt-offscreen` for all 98.
- Rationale: the offscreen platform has no shared display. Shared state: the runner application's QSettings native store
  (src/gui/mainwindow.cpp uses `QSettings()` when no settings file is given; the runner name is mg_studio_tests), the
  QStandardPaths test-mode folders (tests/support/mg_test_main.h enables test mode for every QtTest program; audits,
  transcripts and the key ring ledger go there), and window-start load. MIDI tests use MockMidiOutputPort and only
  enumerate WinMM devices (open nothing), so no device is shared.
- Alternatives: per-test temporary settings and data roots (plan step 6a later part; larger change, needs product
  option plumbing); no lock at all (would let GUI tests write the same settings store at once).

## R2 Which serial tests are out of scope?
- Decision: leave timing and machine-wide cases serial: test_sandbox, test_fluidsynth_loader, perf.*, core.* timing and
  kill cases, credential-store tests, workspace_qt power-loss/kill/lock tests, real_validation tool tests,
  release.offline_pre_acceptance (runs the real studio with the real settings store and watches outbound connections),
  cli/evidence/governance/research serial tests (MG-1198).
- Rationale: their stated reasons are timing or a machine resource, not the offscreen window.

## R3 The three big tests
- Decision: all three stay RUN_SERIAL (spec decision table).
- Rationale: client_parity and authored_replay write only below WORK (scripts say "writes only below WORK"); serial was
  added for timeouts under gate load. kill shard 3 is process-tree kill timing. A named lock would be invented.
- Alternatives: PROCESSORS reservation or splitting, handed to MG-1200.

## R4 Interaction with governance.temp_leak locks
- Decision: set RESOURCE_LOCK with set_tests_properties at the existing sites; temp_leak appends its lock with a
  deferred APPEND at the end of the top directory, so both remain.
