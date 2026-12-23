# Data model: MG-4405

No new record. The checkpoint that `saveAndClose` writes:

| Field | Before | Now |
|---|---|---|
| reason | `close` | `stage` |
| draft (typed text) | none | that of the newest checkpoint when it is of the same version, else none |

The event `session.closed_by_person` is unchanged: checkpoint, running tasks, open decisions, counts.

Newest record of the shown branch: press -> `stage` -> window closes -> `close`; or the window stays open -> stays `stage` until the next
record.
