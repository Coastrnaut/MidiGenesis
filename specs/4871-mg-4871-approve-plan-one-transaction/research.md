# Research: MG-4871

- Decision: one planner-owned transaction with `...In(tx)` forms of each step.
  Rationale: the store has one write transaction at a time (SQLite). transitionIn, writeModeDecisionIn and
  alsoInTransaction already follow this pattern (MG-561, MG-4704). Alternatives: compensating deletes after a failure
  (rejected: a kill between steps still leaves half a record); an idempotent replay at startup (rejected: more state,
  and it still shows "Not approved" for a stored plan).
- Decision: the run is not part of the transaction (Clarification 1).
  Rationale: the run sends requests under its own consent and budget, which no store transaction can undo.
- Decision: "no run" = no task that has left Queued/Ready and no stored request attempt for the session.
  Rationale: these are the records a started run writes first (dispatch intent, task running).
- Decision: prove atomicity with MemoryWorkspaceStore::failCommitAfterForTest(k) for k = 0..5 and with a planted
  failure inside the transaction (failing the k-th write).
  Rationale: with one commit, a failed commit stores nothing whatever k is. The old chain, with several commits, leaves a
  partial record at k >= 1.
