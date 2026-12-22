# Research: MG-2583

## R1 Where a cancelled session is
- Decision: `SessionService::list()` returns every session record with status; status `Cancelled`, cancel time `updatedAt`.
- Rationale: `SessionService::cancel` moves the session and its open tasks; MG-595's `openStatus` filtered these out.
- Alternatives: a new cancel record (rejected: a store change for a read model).

## R2 Billing after the cancel
- Decision: count provider attempts from every stored budget period (`ws::budgetPeriods`, `ws::costTokenView`) that are
  dispatched, have a role among the session's task roles and `createdAt` after the cancel time.
- Rationale: attempts carry role and time but no session id; the text says "by its roles" so the link is honest.
- Alternatives: tie by provider profile (rejected: several sessions share one profile).

## R3 Dispatch after cancel
- Decision: prove with `SessionService::markDispatchIntent` on the cancelled task: refused (`orch.session.dispatch` or closed).
- Rationale: MG-357 rule exists; the test pins it next to the view.

## R4 Unknown counts
- Decision: `unknownUsageAttempts` = attempts in the shown period that were dispatched, are not released and have no recorded usage
  (open or uncertain after a restart). The cost line appends "Unknown: cost of N attempt(s), token use of M attempt(s); they are
  not counted as zero." and, when no attempt has a known cost, "The cost is unknown." The MG-463 totals text is unchanged.
- Rationale: MG-463 text is shared by other views and goldens; appending in the activity keeps them byte-identical.

## R5 Keyboard reach
- Decision: a GUI test with a 300-character `QStatusBar::showMessage`; the button is a permanent widget (kept visible by Qt), tab
  focus is the QToolButton default; Space emits clicked, which opens the view.
