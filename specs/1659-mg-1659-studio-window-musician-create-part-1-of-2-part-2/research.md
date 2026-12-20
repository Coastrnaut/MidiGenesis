# Research: Exclusive solo

- Decision: one song mutation that sets every track's solo flag. Rationale: `StudioDocument::apply` records one undo
  step per call, so one call gives one Undo (FR-002/FR-003). Alternatives: calling `setSolo` per track (one undo step
  per track; the failure the acceptance names).
- Decision: refuse with `mixer.no_change` when the track is already the only soloed track. Rationale: no empty undo
  step (FR-006). Alternative: apply anyway (adds an undo step that changes nothing).
- Decision: keep the State column text. Rationale: `audibility()` already returns `SoloedElsewhere` with the words
  "Silent: another track is soloed" (FR-005).
