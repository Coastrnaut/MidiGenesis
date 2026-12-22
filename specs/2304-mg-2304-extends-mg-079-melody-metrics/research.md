# Research: MG-2304

- Decision: plan diff metric rows come from `computeSymbolicMetrics` filtered by registry category melody.
  Rationale: the same engine and values as `analyze` and `evaluate.compare`; no new computation. Alternative: a new
  melody-only engine call — rejected (two sources of truth).
- Decision: "before" is the stored head score, "after" the preview compile with `--seed`. Rationale: `cmdPlanDiff`
  already compares head and preview. Alternative: recompile the head plan with the same seed — rejected (a detached or
  hand-edited head has no plan).
- Decision: candidate track restriction by filtering a copy of the composition before the screen. Rationale: every mode
  (top, all_voice, combined) then sees the same candidate, and `screenLinesOf` (originality_screen.cpp:241) needs no
  change. Alternative: filter lines per mode — rejected (three places).
- Decision: `--features` only in `all_voice`. Rationale: `top` uses the fixed MG-085 fingerprint and `combined` its own
  span rule; neither has representations to choose. Refused there as `screen.features_mode`.
- Decision: the US2 check runs in core code, compiling both plans with `mgl` and reading the track named Lead.
  Rationale: no executable needed, deterministic. The `analyze --melody-track` path selects the same track's notes.
