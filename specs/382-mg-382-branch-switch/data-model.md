# Data model: MG-382 Branch switch

No new table and no migration.

| Entity | Where | Fields | Rules |
|---|---|---|---|
| Active branch | studio window (memory) | branch record, bridge | Not history; opening starts on main |
| Switch target | memory | branch, verified head snapshot, MG-379 undo state | Archived or unknown refused |
| Pending work | read model | sessions, tasks, pending proposals, latest checkpoint, draft keys | One snapshot; writes nothing |
| Origin branch | candidate record JSON `branch` (new records), WorkbenchPreview.originBranch, composer proposal value, session.branch | branch id | Absent = branch unknown; never rewritten |
| Carried selection | memory | kept tracks/active/notes/range, dropped counts | Stable ids only; deterministic |

## Pending-work membership

- Session belongs to branch B when `session.branch == B` and status is active, paused or interrupted.
- Task is unfinished when its status is queued, running, waiting_review, failed, interrupted or uncertain.
- Pending proposal belongs to B when proposal.status = pending and proposal -> candidate -> task -> session.branch = B.

## Switch state transitions

```text
active A --switch(B)--> [flush pending edit on A] --fail--> active A (refused, error kept)
                        [checkpoint dirty drafts on A (manual)]
                        [resolve B: unknown/archived/content error --> active A (refused)]
                        --> active B (bridge, autosave, checkpoint scheduler of B; selection carried)
```
