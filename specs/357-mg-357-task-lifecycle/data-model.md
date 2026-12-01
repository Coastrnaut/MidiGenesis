# Data model: MG-357 Task lifecycle

- **TaskState**: `queued | ready | running | waiting_approval | succeeded | failed | cancelled | interrupted | uncertain`.
  The final states are succeeded and cancelled.
- **TaskActor**: the label `user`, `system` or `agent:<role>`. The role must be one of the 20 built-in role profiles.
- **AllowedTransition**: (from, to, move name, user, system, agent). There are 23 rows; see the contract.
- **TaskTransition**: task (`tsk_` id), sequence (1, 2, ... per task), from, to, actor label, reason (0..2000 bytes, no
  control characters except tab).
- **Workspace status projection** onto MG-319 `tasks.status`:

  | State | `tasks.status` |
  |---|---|
  | queued | queued |
  | ready | queued |
  | running | running |
  | waiting_approval | waiting_review |
  | succeeded | approved |
  | failed | failed |
  | cancelled | cancelled |
  | interrupted | interrupted |
  | uncertain | uncertain |

  The reverse mapping uses the same pairs and adds two legacy values: `rejected`→failed (reason "rejected") and
  `skipped`→cancelled (reason "skipped"). `queued`→queued: ready is never inferred.
