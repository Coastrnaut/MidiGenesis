# Research: MG-2372

- Decision: a rub is a locked bass note whose start is within MG-208's flam window (ppq/8) of a kick and not on it.
  Rationale: reuses MG-208's own definition of near-miss, so a rub is exactly what MG-208 would call a flam. Alternatives:
  a separate window (rejected: two definitions of the same friction).
- Decision: keep rubs by the existing lock rule and also verify them after each dry run. Rationale: locks already keep
  them; the check turns any future regression into a dropped candidate instead of a silent loss.
- Decision: syncopated = onset tick minus bar start not a multiple of the bar's ticksPerBeat. Rationale: per-bar metre
  (clarification 2), uses TimeMap::ticksPerBeat. Alternative: quarter-note grid (rejected for 6/8).
- Decision: score = round4(0.8 x MG-208 score + 0.2 x share), share 0.5 when not applicable. Rationale: keeps scores in
  [0,1] and mirrors MG-208's 0.5 for missing kicks.
- Decision: JSON keys `deliberate_rubs`, `syncopated_kicks`, `syncopated_met`, `syncopated_alignment` are written only
  when the matching option is set. Rationale: byte identity (FR-007).
- Decision: register tests in tests/agent_insight.cmake (this group's file) to stay off other slots' files.
