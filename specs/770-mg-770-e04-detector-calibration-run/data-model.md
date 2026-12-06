# Data model: E04

- **Case** (cases.json `cases[]`): id `<song>-<transform>-L<level>`, song, transform, level (1..4), seed, targets
  (track, start_tick, end_tick), per detector `motif` / `development` / `screen`: {detected (bool), score (0..1)} or
  `excluded` with reason.
- **Negative** (`negatives[]`): id `<source>-<song>-<transform>`, source (a | b | c), motif_song, transform, against
  (song id or file), related (bool, from RELATED_BY_CONSTRUCTION), per detector {flagged, score} or excluded.
- **Result**: outcome, primary {estimate, interval, p_raw, mde, n, per_song}, secondary {recall per detector, recall by
  transform, false_positive per detector and source with `primary_view` and `sensitivity_view`, related_flags, auc per
  detector (both views), calibrated per detector, folds}, coverage.
- Validation: level in 1..4; scores finite in [0, 1]; a negative on a related pair never enters `primary_view`.
