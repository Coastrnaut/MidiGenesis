# MG-610 evidence (worktree agent, 2026-12-02)

Scripts and documents only; no native build (owner speed rules). The worktree has no build directory, so the
`governance.*` and `docs.*` CTest entries that call Python were run directly from `tests/CMakeLists.txt` with 4 workers
(`governance-docs.log`: 71 pass, 2 fail, 1 skipped of 74).

- Red phase: `red-final-reconcile-round4.log` (12 cases, 6 failures and 4 errors before the Round 4 summary existed),
  `red-release-readiness.log` (3 Round 4 area cases failing before the area existed).
- Green: `green-final-reconcile-round4.log` (12/12), `green-release-readiness.log` (38/38), `green-live-checks.log`
  (handoff OK, handoff self-test 28/28 defects detected, live final reconciliation `incomplete` with 0 integrity errors,
  both report `check` commands OK).
- The two failures in `governance-docs.log`:
  - `governance.ledger_extend_negative`: two MG-582 assertions assumed Round 4 records never change the handoff or the
    readiness areas; updated in `tests/scripts/test_ledger_extend.py` (Round 4 handoff rules H10..H12 excluded from the
    Round 3 scope assertion; the new `round4` area is asserted pending and the other areas unchanged). Rerun alone:
    35 tests OK.
  - `governance.baseline_negative`: copying `.autonomy/evidence/_selftest.log` failed because a concurrently running
    self-test removed it (parallel direct runs without CTest's serialization). Rerun alone: 12 tests OK. Not related to
    this change.
- `docs.check_negative` needs a built target and was skipped here; the lead gate runs it.

The live reconciliation is `incomplete` because MG-607, MG-609 and MG-610 are pending; it becomes `complete` once the
lead records them (covered by `test_complete_once_607_609_610_pass`). No feature was recorded and the ledger was not
edited.
