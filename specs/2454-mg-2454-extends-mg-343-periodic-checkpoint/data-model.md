# Data Model: MG-2454

No stored entity changes. In-memory additions only.

## RecoveryScan (include/midigenesis/workspace/startup_recovery.h), new fields
- `UtcTime headTime` - stored time of the head version (always set).
- `std::optional<DraftAge> draftAge` - set only when a checkpoint exists.
  - `DraftAgeClass cls` - newer | older | same (`draftAgeClassName`).
  - `std::int64_t seconds` - draft time minus head time, whole seconds, signed.
  - `UtcTime draftTime` - the checkpoint's createdAt.
- `std::vector<RestoredItem> restoredItems` - empty when no checkpoint or no bundle.
  - `std::string key`, `CheckpointId checkpoint`, `UtcTime time`.
  - Order: key order of the bundle (sorted), at most `kRecoveryListLimit`.

## ResumeReport (include/midigenesis/orchestration/pause_resume.h), new field
- `std::optional<ws::CheckpointId> checkpoint` - the post-resume stage checkpoint (set on every successful resume).

## Rules
- No checkpoint: `draftAge` empty, `restoredItems` empty, everything else as before (FR-003).
- Resume refused: no checkpoint written (FR-007). Checkpoint write fails: resume returns the error (FR-006); the
  session status change made before it stays as MG-370 leaves it, and the report is not returned.
