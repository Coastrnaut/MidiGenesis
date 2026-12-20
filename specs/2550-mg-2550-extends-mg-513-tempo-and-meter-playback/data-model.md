# Data Model: MG-2550

- `StatedTempo` (ai): + `low`, `high` (double; both 0 unless `range`).
- `ConstraintSet` (ai): + `std::optional<double> tempoEnd` (set only for an accelerando range).
- `SongPlan` (ai): + `std::optional<double> tempoEnd` (40-200 BPM, clamped like `tempo`).
- `ComposeRequest` (gen): + `std::optional<double> tempoEnd` (40-200 BPM, else song.bad_tempo).
- Song tempo map: bar b of N (0-based) gets start + (end - start) * b / (N - 1); N == 1 -> start only.
