# /speckit-converge MG-393 (2026-12-01)

Outcome: converged (tasks.md unchanged by converge).

Checked: FR-001..FR-008, SC-001..SC-004, US1..US4 acceptance scenarios, edge cases, plan decisions (bare tab bar bound
to the model, pages in a stacked widget, dispatcher commands, restore-before-save, hosted editors), constitution II,
V, VI and the migration-flag rule.

- FR-001: MainWindow::Options::shell, main.cpp `--shell`; classic default and unknown value tested.
- FR-002/FR-003: studio_shell.cpp tabs with spoken names; shellAction() menu commands Ctrl+1..Ctrl+5; tab, key and
  menu paths dispatch `actionWorkspace<Name>` (test_workspace_switcher oneInteractionEachWay; core 125 pairs).
- FR-004/FR-005: 15 switches during playback keep play state, transport object, non-decreasing position, song,
  revision and selection; all five page views current (stateAndTransportShared).
- FR-006: restore before save (restored_ flag); restart and damaged-value cases tested.
- FR-007: Edit page hosts the layered roll, keyboard (key audition through the shared transport) and the classic
  editors; Arrange hosts the arrangement timeline view; layered-roll edit is one undo step.
- FR-008: test_keyboard_action_map studio2TableMatchesLiveMap: every classic binding present and unchanged in the
  studio2 window; capability map 0 orphans (also closes the pre-existing velocityLane/expressionLane orphans with
  "Not yet placed" rows, updated when MG-395 hosts the lanes).
- Native left/right navigation on the focused tab bar switches through QTabBar::currentChanged (Qt behaviour; not a
  separate test).

Findings: 0 missing, 0 partial, 0 contradicts, 0 unrequested.
