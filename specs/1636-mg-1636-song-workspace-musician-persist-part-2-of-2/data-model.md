# Data model: MG-1636

- `TakeMode` enum: `Overdub` (default), `Replace`. Ids "overdub", "replace".
- `kMaxRecordOffsetMs = 500`.
- `compensate(take, offsetMs) -> Result<std::vector<CapturedNote>>`: offset outside 0..500 → `record.offset_range`.
  Each note: on = max(0, on - offset); off = max(on + 1, off - offset). Order is kept.
- `KeepResult { std::size_t added, removed; }`.
- `applyTakeMode(Composition&, StableId track, const std::vector<Note>& notes, TakeMode, Tick spanStart, Tick spanEnd)
  -> Result<KeepResult>`: refusals `record.no_track`, `edit.locked` (track locked, a locked note in the span, or a
  region-lock violation), `record.empty`, `record.range`, `record.span` (spanEnd < spanStart). Refusals leave the
  song unchanged. Overdub calls the same append as `applyTake` (removed = 0).
- No stored field; no schema change.
