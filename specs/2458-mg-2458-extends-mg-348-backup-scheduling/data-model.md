# Data Model: MG-2458 (test-only)

- **BranchView**: branch name, head version id, head content hash, and the set of version ids on the branch (from history).
  Compared between the live song, a backup manifest (`snapshot.branches`, `snapshot.revisions`) and a restored workspace.
- **PlanCase**: the RotationInput (backups, folder bytes, live version ids, policy with keep count 2, now) and the
  RotationPlan it produces (`remove`, `keptUnique`). There are two cases: guarded and control.
- **RestoreTrace**: hS (main head at the backup), E (the edit after it), the main version count before and after the
  in-song restore, and the content hashes after the restore and after the undo.
