# Data model: E47 (MG-803)

- **SongCall**: song id, exit code, `outcome` (scored | incomplete), mapping_sha256, pairs (from the product).
- **SongDifference**: song, scored pairs, mentioned (critic@0.15), recall, mean baseline, difference = recall - mean
  baseline. Songs with 0 scored pairs or a failed call are excluded (listed in coverage).
- **ArmTally**: arm, pairs, mentioned, recall with Wilson 95%, persisted, persistence rate, points away (diagnose),
  carry-through (mock).
- **Secondary**: key `E47.secondary.<name>`, estimate, interval, p (per-class binomial only), BH-adjusted p.
- **Result** (runner `result.json`): outcome, primary {metric, estimate, interval, interval_method, p_raw, test, sided,
  n, mde, mde_unit}, song_differences, arms, secondaries, mapping_sha256, coverage, cost_usd 0.
