# Contract: E04 cases and result (frozen before any run)

| Item | Rule |
|------|------|
| Songs | tests/fixtures/r6/main/songs/main-01..24.mgl |
| Transforms | transpose, re_rhythm, ornament, inner_voice, reharmonise, fragment, augment (index 0..6) |
| Seeds | tests/fixtures/r6/main/planted-transform-seeds.json, same seed for levels 1..4 |
| Positive detected | every label occurrence overlapped (same track, ticks overlap) by a non-source match |
| Negative (a) | song ((s + t) mod 24) + 1, s = song number (1..24), t = transform index (0..6) |
| Negative (b) | tests/fixtures/mgl/genres/*.mgl sorted by name, index (7 s + t) mod 5 |
| Negative (c) | MG-286 plans from the corpus loader, sorted by record id, index (7 s + t) mod count |
| Related pairs | main-02/main-03, main-13/main-15 (research/paper 2f4ad7b85); excluded from primary_view |
| Folds | `random.Random(20261203).shuffle(songs)`; first 12 calibration, last 12 test |
| Threshold choice | maximise recall - FP rate on the calibration fold; ties -> higher threshold |
| Outcome order | not_estimable, support (raw p < 0.05 and mean > 0.8), contrary (any type < 0.5), null |

Result keys: `primary.estimate`, `primary.interval`, `primary.p_raw`, `primary.mde`, `primary.n`; p-values appear only
at `primary.p_raw`.
