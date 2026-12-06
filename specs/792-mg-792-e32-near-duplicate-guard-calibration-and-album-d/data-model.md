# Data model: E32 (MG-792)

- **Pair** `{id, kind: positive|reuse|unrelated, song, fold, type (positive only), a, b, score, ratios, reference,
  fingerprint, excluded}`; `song` is the cluster (the original song for positives, the first song for negatives);
  `score` = max over `ratios`; `excluded` holds the technical reason when the guard did not measure the pair.
- **Ratios** per pair: for each representation r and comparison c in {whole, span}: value / provisional threshold
  (whole: the whole-song `resemblance`, the guard's whole rule; span: `span_max`, the largest track-span containment), skipped when the threshold is null.
- **FoldThreshold** `{calibrated_on, tested_on, k, candidates, reuse_flags, reuse_n, recall_calibration}`.
- **SongRecall** `{song, fold, flagged, n, recall}` under the other fold's k.
- **AlbumCount** `{brief, seed, arm: off|on|C, flagged_pairs, excluded}`; per brief the mean over completed seeds.
- **Result** (runner schema): `outcome`, `primary {estimate, interval, p_raw, test, mu, n, support_raw, mde, per_song,
  thresholds}`, `secondary {...}`, `reason` when not_estimable or contrary.
- Validation: a threshold is computed from calibration-fold pairs only; a pair with an excluded guard call never enters
  a rate; related-by-construction pairs never become negatives.
