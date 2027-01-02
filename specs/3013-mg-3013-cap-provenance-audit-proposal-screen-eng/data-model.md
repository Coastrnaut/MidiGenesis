# Data Model: MG-3013

## RoleCompletion (Qt-free)
- role: string (from the run order)
- finished: bool
- reason: "" | "step_budget" | "not_started" | "stopped" | "answer_cut_off"
Rules: in skippedRoles -> step_budget; else not in startedRoles and status is cancelled or failed -> not_started; else the run was stopped at it before an answer came -> stopped; else the last answer of a reviewer that its step asked was truncated -> answer_cut_off; else finished. Order: run order.

## SessionTask (stored, mg.composer.session/1)
- role, status (unchanged list), reason (optional, <= 32 bytes, one of the codes; written only when non-empty)
- step_budget / not_started / stopped -> status "skipped"; answer_cut_off -> status "done" with the reason.

## Role cell text
- non-empty role -> the role id; empty role on a milestone -> "person"; any other empty role -> "role not recorded".
