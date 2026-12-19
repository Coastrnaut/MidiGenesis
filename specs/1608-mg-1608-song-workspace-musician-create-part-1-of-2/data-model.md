# Data Model: Apply exactly what was previewed

- **StrategyPreview** (existing, MG-256): request (strategy, params, seed, role, startBar, bars), pipeline, result, notes.
- **PreviewApplyReport**: target track id, number of notes written, the pipeline apply report.
- **PreviewSlot** (session only): optional held preview, base revision token, branch id. States: empty -> held (hold) ->
  empty (apply succeeded, or dismiss). A refused apply keeps the preview held.
