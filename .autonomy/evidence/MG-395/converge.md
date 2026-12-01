# /speckit-converge MG-395 (2026-12-01)

Outcome: converged (tasks.md unchanged by converge).

Checked: FR-001..FR-007, SC-001..SC-004, US1..US4, edge cases, plan decisions (Qt-free layout table, shell docks,
versioned per-workspace layouts, professional parts of the Edit page), constitution II, V, VI.

- FR-001: actionToggleLevel (Ctrl+Shift+L, View > Professional level), header levelToggle, `shell/level` restored
  (savedLayoutRoundTripRestartAndReset checks Professional after restart).
- FR-002/SC-001: levelSwitchKeepsTheSameProject: 20 switches (action, header button, keyboard) with the same
  StudioDocument object, revision, song text, undo, dirty flag, selection serial and playing transport; undo afterwards
  undoes the edit made before the switches.
- FR-003: five shell docks; edit timeline and velocity/expression lanes only at the Professional level.
- FR-004/SC-002: core.shell_layout (21 panels, Professional union = catalog); defaultLayoutsPerWorkspaceAndLevel.
- FR-005: everyPanelAvailableAtBothLevels (each dock opened by a View command at both levels).
- FR-006/SC-004: save, round trip, restart and reset; restore reads level and workspace before applying either.
- FR-007/SC-003: test_keyboard_action_map studio2 table (all classic bindings unchanged plus the new rows).
- Capability map: 0 orphans; the arrangement panel rows now name their Studio 2.0 docks.

Findings: 0 missing, 0 partial, 0 contradicts, 0 unrequested.
