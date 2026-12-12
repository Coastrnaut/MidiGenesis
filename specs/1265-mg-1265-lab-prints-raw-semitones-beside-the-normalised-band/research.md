# Research: MG-1265

- Finding: registry formulas: `pitch.range_semitones` "normalized = min(1, raw / 60)", `interval.mean_abs` "normalized =
  min(1, raw / 12)", seam pitch jump "normalised min(1, raw / 12)". Decision: parse the text `min(1, raw / N)`.
  Rationale: one source of truth (the registry). Alternative: a hard-coded table of scales (rejected; drifts).
- Finding: in the committed c04 report, candidates -002 and -003 (`collatz_melody`) have normalised range 0.3000 =
  18/60. The AC's 0.375 corresponds to 18/48; the test asserts the registry pairing (spec clarification 3).
- Decision: the candidate-table cell is `0.3000 (18 semitones)`; band `0.2000 .. 0.6000 (12 .. 36 semitones)`.
