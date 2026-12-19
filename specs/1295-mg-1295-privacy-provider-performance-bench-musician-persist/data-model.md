# Data model: MG-1295 (in memory only)

- `CommitUndoBudgets {previewMs = 250, commitMs = 15000, undoMs = 15000}`
- `CommitUndoStages {preview, commit, undo}` - replaceable functions; defaults call the shared paths.
- `CommitUndoReport {previewMs, commitMs, undoMs, ran flags, notesBefore, changedByEdit, restoredByUndo, versionsAdded,
  error, overBudget (stage names), pass, text}`
