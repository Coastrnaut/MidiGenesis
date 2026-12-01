# Data Model: MG-367 Guided mode

## PlanDigest

`sha256Hex(graph.toJson().dump())` of the session's MG-358 task graph as loaded by MG-359 (64 lowercase hex).

## ModeDecision (event payload `mg.mode.decision/1`)

| Field | Type | Rule |
|---|---|---|
| `schema` | string | `mg.mode.decision/1` |
| `decision` | DecisionId | the MG-338 decision record written in the same transaction |
| `subject` | `plan` \| `patch` | |
| `choice` | `approve` \| `reject` \| `revise` | |
| `actor` | string | always `user` |
| `rationale` | string | <= 2000 bytes, no control characters other than tab |
| `planDigest` | string | digest of the plan current at decision time |
| `task` | TaskId \| absent | patch only |
| `candidate` | string | patch only: MG-363 record hash |
| `baseRevision` | RevisionId | plan: target head at decision time; patch: the candidate's base |
| `resultRevision` | RevisionId \| absent | patch approval only |

Event: kind `mode.decision`, subject = session id, created at the injected clock time.
Decision record: kind approve/reject/revise (`ws::DecisionKind`), proposal none, base revision and result revision as
above, actor `user`, rationale.

## GuidedStatus

- `planDigest`, `planApproved` (newest plan decision for that digest is approve), `planChoice` (newest choice for that
  digest, if any)
- `decisions`: every `mode.decision` of the session, oldest first
- `pending`: tasks in `waiting_approval` with their stored candidates (MG-363, oldest first)

## Gate rules (guided sessions only)

| Move | Rule | Error |
|---|---|---|
| queued -> ready, ready -> running | plan approved | `orch.guided.plan_pending` |
| running -> succeeded | task has no stored candidate | `orch.guided.approval_required` |
| any other | MG-357 / MG-359 rules only | |
