# Data Model: MG-2550

- `StatedTempo` (ai): + `low`, `high` (double; both 0 unless `range`).
- `ConstraintSet` (ai): + `std::optional<double> tempoStart, tempoEnd` (set only for an accelerando range). `tempo` keeps
  the midpoint, so every other reader of the constraints (generate --prompt, studio briefs, benchmarks, the GUI tempo
  box) is unchanged; only `planFromConstraints` uses the two bounds.
- `SongPlan` (ai): + `std::optional<double> tempoEnd` (40-200 BPM, clamped like `tempo`).
- `ComposeRequest` (gen): + `std::optional<double> tempoEnd` (40-200 BPM, else song.bad_tempo).
- Song tempo map: bar b of N (0-based) gets start + (end - start) * b / (N - 1); N == 1 -> start only.
