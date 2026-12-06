# Data model: MG-815

- **Shape** (per R6-004 song): `{song, ppq, tempo_usec, metre [num, den], quarters}` from its realised SMF.
- **Control**: `{unit "<kind>-<song>-s<seed>", kind: chord|arpeggio|random, song, seed, sha256}` (controls.json, written
  before scoring).
- **Item**: `{set: songs|claude|qwen|<kind>, unit, cluster (prompt for recorded plans), status, values {metric: number|null},
  composite: number|null}`.
- **Separation row** (per-metric.json): `{metric, kind, direction: higher|none, generator, reference_set, n_ref, n_ctrl,
  auc, interval [lo, hi], p_raw (headline, directed only), above_median: bool}`.
- **Result**: `outcome`, `primary {metric, estimate, interval, p_raw, mde: 0.90, by_generator {kind: {auc, interval,
  p_one_sided}}, binding_generator}`, `secondaries [{id, metric, generator, reference_set, auc, interval, p_raw}]`,
  `secondary {above_median, registry_share, recorded, permutation}`, `coverage[]`, `reason` when not support.
