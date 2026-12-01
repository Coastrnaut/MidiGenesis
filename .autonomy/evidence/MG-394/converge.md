# /speckit-converge MG-394 (2026-12-01)

Outcome: converged (tasks.md unchanged by converge).

Checked: FR-001..FR-009, SC-001..SC-004, US1..US4, edge cases, plan decisions (offline brief compiler in mg_core, job
path through MainWindow::composeAsync, separate harness mode), constitution II, V, VI.

- FR-001/FR-009 page and controls: src/gui/simple_compose_page.cpp; spoken names checked in test_simple_mode.
- FR-002/FR-003: src/shell/simple.cpp (compilePrompt -> overrides -> planFromConstraints -> requestFromPlan); 7
  refusal kinds in core.shell_simple; the window shows the refusal and starts no job (emptyStateAndRefusals).
- FR-004/FR-005: flow table and no-percentage texts in core.shell_simple; job state from JobManager::state.
- FR-006: attached journey commits a `w1-` version; cancel leaves the song unchanged (cancelLeavesSongUnchanged).
- FR-007: Listen triggers actionPlay (transport playing); Open in Edit switches to Edit and keeps playing.
- FR-009/SC-001: ux.studio2_first_song: `first song (studio2 simple): primary=2 outcome=completed runs=3 stable=yes`
  (first-song-journey.log); classic ux.usability_baseline unchanged and passing.
- No network object is created by the page (test asserts none exists after the journey).

Findings: 0 missing, 0 partial, 0 contradicts, 0 unrequested.
