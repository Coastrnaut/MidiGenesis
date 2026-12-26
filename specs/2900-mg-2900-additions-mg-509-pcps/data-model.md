# Data model: Restore works for every rejection

## Rejection step (read model, not stored)

| Field | Meaning |
|---|---|
| version | the candidate version the step is about |
| rejected | true for a rejection, false for a restoration |
| event | the event's id; empty for the composer session's saved state |
| actor, reason | from the record; empty when it is damaged or has none |
| at | the event's time; for the saved state the time of its checkpoint |

Rules:

- The steps of a version are in storage order, a saved-state step first.
- A step repeats the state before it (rejected after rejected) only when a `candidate.rejected` record says so; the inbox's and the command line's own records beside it add no step.
- A saved-state step is added as the oldest step, and only when the recorded steps don't already begin with a rejection.
- The version is rejected when its last step is a rejection. Without a step it is open.

## State

```text
open --reject in any place--> rejected --Restore (person)--> open
```

Refused without a write: reject when rejected, Restore when open.
