# Research: MG-1926

- **D1 What is already met**: link/include/header/constant independence of `mg_oracle_metric_family` (MG-843,
  `governance.oracle_independence`, 8/8 planted targets). Not met: a hand-checked planted value.
- **D2 Mode**: `hand <song.json>` reads the song's `song` object with the oracle's own `docFromJson` and prints every
  value of the eleven symbolic families. Alternative: reuse `check` with a fake dump (rejected: `check` also needs audio
  clips and preview WAVs, and compares with the product's dump, not with a hand value).
- **D3 Values**: `pitch.range_semitones` = 67 - 60 = 7 (exact); `pitch.class_entropy_weighted` with duration weights
  480, 480, 960 over C, E, G: -(0.25 log2 0.25 * 2 + 0.5 log2 0.5) = 1.5 bits (abs 1e-12).
- **D4 Negative case**: the driver compares once more with the range expected as 8 and requires the mismatch.
- **D5 Honesty**: the test keeps its PASS_REGULAR_EXPRESSION and is also judged by FATAL_ERROR on any failure; the new
  driver input (the oracle binary) is checked against tests/r6/end_user_paths/honesty-reasons.json by
  `mg_repo_check test-honesty`.
