# Data model: MG-202 Composition state

## Snapshot (immutable)

| Field | Type | Rule |
|---|---|---|
| sequence | uint64 | 1 for the initial snapshot, +1 per commit |
| parent | uint64 | 0 for the initial snapshot |
| contentRevision | string | `mgl::revisionOf(project)` |
| project | `mgl::Project` | plan + score of record |
| motifs | `MotifEntry[]` | every resolved theme (phrase=false) then phrase (phrase=true), by name |
| timeline | `TimelineSummary` | totalBars, ppq, key text, meters (`N/D@bar`), tempos (bpm list), sections |
| constraints | `IntentConstraint[]` | sorted by id, unique ids, at most 256 |
| locks | `LockSummary` | locked track names, note ids (ascending), chord indices, section labels |

## IntentConstraint

id (identifier 1..64), kind (genre|mood|tempo|key|meter|duration|form|energy|narrative|motif|harmony|range|exclude|other),
value (1..500 bytes), hard (bool), owner ("user" or lowercase role id 1..32), rationale (0..2000 bytes).

## ChangeRequest

author ("user" or role id), baseSequence, baseRevision, kind, rationale (<= 2000 bytes) and the payload of its kind:

| Kind | Payload |
|---|---|
| transaction | `mgl::Transaction` (its baseRevision is set to the request's baseRevision when empty; must match otherwise); optional constraintEdits |
| plan_revision | `mgl::Document plan`, optional seed; optional constraintEdits |
| constraint_update | constraintEdits (upsert / remove) |
| lock_update | lockEdits (track name / note id / chord index / section label, locked flag); author must be "user" |
| revert | revertTo (retained sequence) |

## PendingChange lifecycle

`pending` --approve (base current, approval matches)--> `applied`
`pending` --approve while base not current--> `stale` (terminal)
`pending` --reject--> `rejected` (terminal)

## Approval

pendingId, contentRevision (= the pending change's baseRevision), approver (non-empty).

## RevisionRecord

sequence, parent, contentRevision, author, kind, rationale, approver, pendingId, summary (difference summary text).

## Error codes

`orch.state.stale`, `orch.state.lock_violation`, `orch.state.not_permitted`, `orch.state.invalid_request`,
`orch.state.bad_constraint`, `orch.state.mgl` (with MGL diagnostics), `orch.state.empty_change`,
`orch.state.limit`, `orch.state.unknown_pending`, `orch.state.not_pending`, `orch.state.bad_approval`,
`orch.state.evicted`.
