# Data model: MG-2440

- **InterveningVersion**: `revision` (RevisionId), `sequence` (uint64), `kind` (operation name from revisionMetadata,
  e.g. manual_edit, approve, undo), `author` (actor label), `scope` (the version's scope label).
- **InterveningChange**: `versions` (oldest first), `truncated` (bool; the history limit ended the walk before the base).
- **ReapplyOutcome**: `commit` (CommitResult, set when stored), `intervening` (InterveningChange), `conflicts`
  (MergeConflict list; empty when stored), `applied` ("kind:identity" items taken from the person's change).
No stored data changes.
