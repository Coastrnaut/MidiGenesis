# Data model (MG-4854)

No new record and no new field.

| Decision | Written in one transaction, in this order |
|---|---|
| Handoff | per moved task: the task row and a `task.assignment` event; then one `orch.handoff.applied` event naming all of them |
| Run policy | when the mode changes: the session row and a `session.mode` event; when milestones change: the milestones event; then the policy event |

Identifiers and times are drawn in the same order as before, so a successful decision stores the same records.
