# Data model (MG-822)

- **Primary**: `{entry: "ENN", key: "ENN.primary", family, frozen_outcome, frozen_estimate, frozen_outcome only in result.json (the Holm-adjusted p is copied read-only to frozen-beside.json, D3),
  raw: path + sha256 from the source manifest}`.
- **Declaration** (`stats.py` multiverse input): `{entry, primary, dimensions: [{name, options, preregistered}],
  resamples: 1999, raw_sha256}`; options exactly E39's levels; skipped dimensions listed in `skipped`.
- **Curve** `curves/ENN.json` (`mg.multiverse.curve/1`) and `curves/ENN.svg`.
- **Result** `result.json`: `outcome` (support when every analysed primary has a label and both controls are labelled
  correctly; not_estimable "void" on a mislabelled control), `primary: {metric: "same-sign share per primary", estimate (median share, D5), mde "not_applicable ...", per:
  [{entry, share, label, n, sampled}]}` with no p, `secondary: {significant_share, median_effect, effect_range,
  most_influential_dimension, label_changes, skipped_dimensions}` per primary, `not_run: [{entry, reason}]`,
  `family: null`, `moves: []`.
