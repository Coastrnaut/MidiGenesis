# Data Model: MG-371 Cancellation semantics

## CancellationRecord (event `session.cancel_record`, subject = session, payload `mg.cancel/1`)

| Field | Rule |
|---|---|
| `actor` | `user` or `system` |
| `reason` | <= 2000 bytes, no control characters other than tab |
| `cancelled` | task ids moved to cancelled (every non-final task at cancel time) |
| `inFlight` | attempt ids in state dispatched at cancel time (outcome unknown; may have been charged) |
| `abandoned` | attempt ids in state intent resolved as abandon (person cancel only) |
| `pendingNeverSent` | attempt ids in state intent left for the person (system cancel) |
| `kept` | number of succeeded tasks (unchanged) |

## StreamOutcome

`complete` (message_stop seen) | `failed` (protocol or error event) | `cancelled` (token tripped); `events` consumed.

## Admission rule

Refuse (`orch.cancel.cancelled`) when a record exists or the session status is cancelled.
