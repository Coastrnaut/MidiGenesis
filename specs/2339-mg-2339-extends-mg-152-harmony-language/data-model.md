# Data model: MG-2339

- Document.cueSeconds: optional double, 0 < x <= 3600, at most 3 decimals; JSON `cue_seconds`; once per plan.
- Cue fit (computed, not stored): tempoBpm (3 decimals), bar (the last section's first MGL bar), endSeconds, residualMs.
- Inspect JSON (cue plans only): sections[i].start_seconds / end_seconds (3 decimals); `cue` {seconds, end_seconds,
  tempo_bpm, bar}.
