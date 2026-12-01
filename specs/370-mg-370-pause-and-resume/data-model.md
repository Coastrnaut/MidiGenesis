# Data Model: MG-370 Pause and resume

## Events (subject = session)

| Kind | Payload schema | Fields |
|---|---|---|
| `session.pause_requested` | `mg.pause.request/1` | `actor`, `reason` (<= 2000 bytes), `requeued` (task ids), `abandoned` (attempt ids) |
| `session.pause_settled` | `mg.pause.settled/1` | `checkpoint` (checkpoint id), `branch` |
| `session.resumed` | `mg.pause.resumed/1` | `actor`, `requeued` (interrupted task ids moved to queued) |

## PauseState (derived)

- `running`: no pending request and session active
- `pausing`: newest request is after the newest resume and the session is active; `runningTasks` = count
- `paused`: session status paused (or interrupted)

## ResumePlan (derived, read-only)

`checkpoint` (latest MG-326 checkpoint of the target branch), `completed` (succeeded tasks), `toRun` (queued, ready),
`waitingApproval`, `interrupted`, `uncertain`, `failed`, `pendingDecisions` (MG-341 decisions of this session's attempts).

## ResumeReport

`requeued` (interrupted -> queued), `kept` (succeeded count), `untouched` (uncertain tasks and pending attempts).
