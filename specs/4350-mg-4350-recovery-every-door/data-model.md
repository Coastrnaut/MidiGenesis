# Data model: MG-4350

No stored format changes. Read only:

- **Branch** (`ws::BranchRecord`): id, name, kind, archived. Archived branches are skipped.
- **Checkpoint** (`ws::CheckpointRecord` via `WorkspaceService::latestCheckpoint(branch)`): branch, reason (Stage,
  Periodic, Close, ...), createdAt. The branch with the newest `createdAt` is the branch last worked on; main on a tie or
  when no branch has one.
- **Recovery scan** (`ws::RecoveryScan`, MG-346): read on the branch opened; `needsAttention()` decides whether the
  question is asked.

State per open: question on (window) -> scan -> asked (needsAttention) -> Recover | Open read-only (also Escape, close) |
Export (file written, then read-only) -> attached -> `workspaceAttached()` -> after-open steps.
