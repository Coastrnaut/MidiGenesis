# Research: Apply exactly what was previewed

- Decision: write the stored `PipelineResult` of the preview with the existing `applyPipeline`, then compare the added
  notes with the preview. Rationale: `applyPipeline` already never regenerates; it can drop notes outside the region and
  shorten notes at its end, which the comparison catches. Alternatives: re-running the strategy at apply time (rejected:
  can differ when the context moved); trimming silently (rejected by the AC).
- Decision: a workspace apply goes through `DocumentBridge::approve` with the preview's base token and branch. Rationale:
  stale and cross-branch guards already exist there (MG-327, MG-382). Alternative: `edit()` (rejected: it uses the current
  head, so a preview of an older song would be applied silently).
- Decision: dismiss is a state change of the holder only. Rationale: the AC requires no version; no decision is recorded
  for a preview that never entered the song.
