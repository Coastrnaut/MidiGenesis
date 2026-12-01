# /speckit-converge MG-392 (2026-12-01)

Outcome: converged (tasks.md unchanged by converge).

Checked: FR-001..FR-010, SC-001..SC-004, US1..US3 acceptance scenarios, plan decisions (Qt-free module in mg_core,
non-owning song reference, refusal order, Undo/Redo through the dispatcher, RUN_SERIAL), constitution I, II, V, VI.

- FR-001/FR-002/FR-003: src/shell/presentation.cpp (publish no-op rule, serial, views, staleViews); static_assert on the
  non-owning `const Composition*` type in tests/core_standalone/shell_presentation_check.cpp.
- FR-007/FR-008: src/shell/commands.cpp refusal chain and bounded log; refusal table x 5 sources in the core check.
- FR-009: src/gui/mainwindow.cpp creates ShellPresentation; actionUndo/actionRedo dispatch; test_shell_presentation
  (legacy and attached tokens, menu vs button identical, stale refusal).
- FR-010: core-only Debug build and core.shell_presentation pass (core-verification.log).
- Pre-existing failure noted, not caused by this feature: ux.capability_map reports orphans velocityLane and
  expressionLane (MG-423/MG-424 controls without capability rows); fixed when the lanes are hosted (MG-395).

Findings: 0 missing, 0 partial, 0 contradicts, 0 unrequested.
