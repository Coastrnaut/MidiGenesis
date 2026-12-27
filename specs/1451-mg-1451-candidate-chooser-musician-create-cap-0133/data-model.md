# Data Model: MG-1451

- **ChooserScope**: `kind` (track|region|phrase), `tracks` (StableId list; exactly 1 for track and phrase), `startBar`, `endBar` (half-open, 0-based like RegenSpec), `engine` (track scope: required, must differ from the track's recorded engine).
- **AlternativesRequest**: `scope`, `count` (1..8), `seed` (uint64), `actor`.
- **Alternative**: `candidateRecord`, `branch`, `seed`, `metricChanges` (MetricDelta list), `duplicateOf` (record or "").
- **RestyleRequest**: `style`, `seed`; **RestyleResult**: `candidateRecord`, `branch`, `melodyTrack`, `regenerated` (tracks), `skipped` ({track, reason: locked}).
Validation: count outside 1..8 → `cand.choose.count`; empty/unknown tracks or bars outside the song → `cand.choose.scope`; phrase across sections → `cand.choose.phrase`; engine unavailable for role → `cand.choose.engine` (lists available); no Lead track → `cand.restyle.no_melody`; melody notes or sections changed by a restyle → `cand.restyle.melody_changed` (pure check `checkRestyleKeepsMelody`); locks → the MG-1059 errors.
