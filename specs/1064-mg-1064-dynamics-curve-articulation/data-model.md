# Data model: MG-1064

- **VelocityCurve**: `points` [(tick >= 0, factor 0.25..2.0)] strictly increasing ticks; `spanEnd` > first tick;
  `tracks` (indices). Report: edited, clamped, lockedSkipped.
- **ArticulationRequest**: `track` index, `spanStart` < `spanEnd`, `kind` staccato|legato, `ratio` (0,1] (staccato),
  `overlap` 0..60 ticks (legato). Report: edited, lockedSkipped.
- **ArticulationViolation**: `code` (articulation.hanging_note | boundary_drift | nonpositive_duration), `noteId`,
  `tick`.
