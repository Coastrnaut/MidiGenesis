# Data model: lock rule

No stored data changes.

- **LockDelta** (`before`, `after`): the keys of all locks of the two songs: track names and identities, notes, chords,
  sections by name and by place, regions. `changed()` is true when the sets differ. `exempt()` are the locks that the step
  clears, without the bare track name (MG-829).
- **LockStep**: `Edit` (locks must be the same), `LockChange` (only locks may change), `PlanCompile` (as Edit; the advice
  speaks of the plan), `GoingBack` (undo, redo, restore: may change locks, is not asked how locked bars are heard).
- **ListeningAids**: `Strict` (a locked track is compared whole) or `Allowed` (mute, solo and group may differ).

| Step of the person | Classic song | Song folder |
|---|---|---|
| edit, undo in a passage | Edit or LockChange, by LockDelta | the same, by `gestureKind` |
| approval | Edit; changed locks are refused | the same |
| plain Undo, Redo | not checked | GoingBack |
| load a song | not checked | Edit or LockChange |
