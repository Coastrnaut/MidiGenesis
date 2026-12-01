# Data model: MG-346 Startup recovery

No schema change.

## Classification (from durable records only)

| Condition | Rule |
|---|---|
| dirty | any task of an active/paused session is running, OR the latest checkpoint is not a close checkpoint, OR the latest close checkpoint does not name the current head (versions stored after the close) |
| interrupted | not dirty, and some unfinished session (active, paused, interrupted) has interrupted or uncertain tasks |
| clean | otherwise (also: no checkpoint at all, with the note "no close record") |

Pending request decisions (MG-341) are always listed and make the scan "need attention" even when clean.

## RecoveryScan

| Field | Meaning |
|---|---|
| condition | clean / interrupted / dirty |
| reasons | plain sentences (no paths) |
| head | stored head snapshot (the committed boundary) |
| checkpoint | latest checkpoint with its draft text |
| activeTasks / interruptedTasks | task records (running; interrupted or uncertain) of unfinished sessions |
| nextTask | first unfinished task (queue order) of the most recent unfinished session |
| pendingProposals | proposals with status pending |
| pendingDecisions | MG-341 unresolved requests |
| actions | recover, open_read_only, export (recover first) |
