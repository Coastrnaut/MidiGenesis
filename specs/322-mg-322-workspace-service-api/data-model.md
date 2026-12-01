# Data Model: MG-322 Workspace service API

| Entity | Fields | Rules / MG-319 mapping |
|---|---|---|
| WorkspaceRecord | id, title, createdAt, schemaVersion, appVersion | `workspace` singleton row |
| BranchRecord | id, name, kind (main/draft/alternative), head, forkedFrom, archived, createdAt | `branches`; name unique 1..128 bytes; exactly one main |
| RevisionRecord | id, sequence, branch, envelopeHash, scoreHash, planState, planHash?, constraintHash, lockHash, author, reason, scope, createdAt, parents[] | `revisions` + `revision_parents` (ordinal 0..7); sequence global, strictly increasing |
| CheckpointRecord | id, branch, revision, session?, draftHash?, reason (timer/stage/close/manual), createdAt | `checkpoints`; draft stored as blob kind `draft` |
| EventRecord | id, kind, subject?, payload (JSON <= 16 KiB), createdAt | `events` (seq autoincrement) |
| Actor | kind (user/agent/system), role | author text "user", "agent:<role>", "system" (<= 32 bytes) |
| ChangeRequest | branch, baseToken, proposed envelope, kind, reason (<= 2000 B), scope (<= 2000 B), mergeParents | kind: manual_edit, lock_change, mgl_compile, undo, redo, restore, agent_patch, merge, approval, constraints |
| StagedChange | branch, baseRevision, baseToken, projectedHash, noop, kind | no storage effect |
| CommitResult | revision, sequence, token, event | |
| Snapshot | workspace, branch, revision, token, envelope | immutable value |

State transitions: branch head moves only by commit/restore (compare-and-commit); revisions, blobs, events and
checkpoints are append-only.

Permission matrix (FR-005/FR-006):

| Caller | main branch | lock summary change | approval kind | agent_patch kind | checkpoint |
|---|---|---|---|---|---|
| user | yes | lock_change/undo/redo/restore only | yes | no | yes |
| agent | no | never | no | only kind allowed | no |
| system | yes | never | no | no | yes |
