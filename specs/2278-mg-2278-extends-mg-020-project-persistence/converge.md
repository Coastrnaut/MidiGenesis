# Converge (first look, the builder's own): MG-2278

2026-12-31, branch feat/night-group-3 at f618e7ba0f. By reading only: nothing was built or run on this branch.

The test of record is `backlog.r8_005.ac01` (`test_recovery_decline_keeps`). It checks what the program does already; the product was not changed.

| Item | Where | Test | State |
|---|---|---|---|
| FR-001 | `checkRecovery` in src/gui/mainwindow.cpp, unchanged | classicDeclineKeeps (No, Escape, close) | written, not run |
| FR-002 | the workspace question in mainwindow.cpp, unchanged | workspaceDeclineKeeps (Open read-only, Escape, close, and Export: the folder keeps its bytes) | written, not run |
| FR-003 | unchanged | both cases, a second start or opening | written, not run |
| FR-004 | unchanged | onlyConfirmedDiscardRemoves (confirmed, Escape, a delete that fails) | written, not run |
| FR-005 | the test's own check | theOracleSeesALostJournal; offscreen, temporary folders, no provider | written, not run |

There is no red commit: the only commit is c0b920dc4d, and the test should be green at once. A red result is a fault of the program or of the test, not
something to adjust.

Open: every box, for a reader or a log (T008 first), and an outside converge. Gaps found: none, so no task was
added.
