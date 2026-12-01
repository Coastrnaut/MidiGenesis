# Data model: MG-345 Graceful shutdown

No schema change. Records written by a close: the manual-edit version (MG-342), `task.transition` events and task status
projections plus session status change for moved tasks (MG-359), one `checkpoints` row with reason close (MG-343).

`ShutdownReport`:

| Field | Meaning |
|---|---|
| clean | the close checkpoint was written (every earlier step succeeded) |
| readOnly | nothing was written (read-only opener) |
| edits | FlushResult of the pending edit (nothing / committed / no_change / refused / failed) |
| moved | (task id, new state) for every task moved by the restart rule |
| sessionsInterrupted | sessions whose status became interrupted |
| closeCheckpoint | the close checkpoint record, when written |
| failures | errors in step order (refusals of the edit are listed but do not block the close) |

```text
stopDispatch -> flush edits --failed--> report (no close checkpoint)
                     |ok/refused/nothing
                     v
            mark running tasks (per session) --failed--> report (no close checkpoint)
                     |ok
                     v
            close checkpoint --failed--> report; --ok--> clean
```
