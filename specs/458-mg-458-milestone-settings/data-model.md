# Data model: MG-458 Milestone settings

## run.policy event (schema mg.run.policy/1, subject = session id)

| Field | Rule |
|---|---|
| version | 1, 2, ... (0 is the implicit policy derived from the session mode, never stored) |
| mode | guided / collaborative / autonomous (equals the MG-359 session mode after the change) |
| milestones | [{name, tasks: [plan keys]}] (collaborative; copy of the MG-368 definition, may be empty) |
| limits | {maxRequests 0..10000, maxSeconds 1..604800, maxCostMicros 0..10^9} (MG-369 validateLimits) |
| acceptance | stage_valid / hold_all |
| statements | [{grants: bool, text}] exactly as previewed |
| kept | [{task, key, version, transitions}] tasks running / waiting_approval / uncertain at the change |
| actor | "user" |
| rationale | <= 2000 bytes, optional |

## Effective policy of a task

1. Latest stored version L (or version 0).
2. If L.kept contains the task with version k and transition count n, and the task history after n holds no move to
   ready, the effective version is k. Otherwise it is L.

## Stage milestones (suggestion)

Foundation = form, harmony, motif; Parts = bass, rhythm; Arrangement = orchestration, expression; Review = review.
Empty groups are left out.
