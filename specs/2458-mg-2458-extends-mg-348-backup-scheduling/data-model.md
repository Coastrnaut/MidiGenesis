# Data Model: MG-2458 (test-only)

- **BranchView**: branch name, head version id, head content hash, and the set of version ids on the branch (from its
  history). Compared between the live song, a backup manifest (its branches and versions) and a restored workspace.
  Rule: a backup's view of "idea" equals the live view at the tick (FR-001); a restored view equals the backup's (FR-002).
- **PlanCase**: the rotation input (backups, folder sizes, live version ids, policy with keep count 2, now) and the plan
  it produces (removal list, kept-for-unique count). Two cases: guarded and control (FR-003).
- **RestoreTrace**: hS (main head at the backup), E (the edit after it), the main version count before and after the
  in-song restore, and the content hashes after the restore and after the undo (FR-004/005).
- State: live song -> backup k (k = 1..3) -> restore (new workspace) | in-song restore -> undo.
