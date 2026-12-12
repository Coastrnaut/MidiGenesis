# Deviations E39

- E39 D1: stats.py's validated dimension table (MG-714) had aggregation {seed_mean, seed_median} and interval {percentile, bca}; the entry freezes aggregation {seed mean, seed median, first seed only} and interval {percentile, cluster percentile}. MG-822 added first_seed and cluster_percentile with validation cases (governance.r6_multiverse); bca is not used. A cluster interval with fewer clusters than the validated minimum (validated_methods.json) is not estimable; the estimate, test and sign of that specification are unchanged.
- E39 D2: each source must store its per-unit raw table as results/E-NN/raw.json (mg.multiverse.raw/1 with the source's frozen level per dimension in `preregistered` and the non-applicable dimensions in `skipped`) and list its sha256 in manifest.json `raw_tables`; a source without one is not_run in E39 with the reason `no raw table`, and the result lists every such source.
- E39 D3: the Holm-adjusted p of R6-090 is shown beside each label in frozen-beside.json (read-only copy of family-table.json), not in result.json, whose runner check refuses any adjusted value.
- E39 D4: the seed rule 'one random.Random per cell, seeded from the cell id' is met by the validated curve's fixed seeds: every specification's bootstrap uses seed 20261203 and the stratified sample its own random.Random(20261203).
- E39 D5: the primary estimate is the median same-sign share over the labelled primaries (a descriptive summary; the per-primary shares and labels are the result) and the MDE is not applicable (census).

<!-- mg-deviation-report:begin -->
## Generated deviation report

Registry: internal. Entry E39 sha256 f0dd08789f28f9350955dab5a405007ccb6503eadbed53e0bbffad6fbb1b38be is frozen in scripts/experiments/frozen.json of this repository (driving commit 3b30d4a9b24cd65b24980afd7a4dd8822cbb1bed, run started 2026-12-12T09:56:09Z); no third-party registry was used.

none

Not declared (not checked): arms (D1, X1); intervals (D3); unit (D4); fault_classes (D5); predictions (D8); parameters (D9); registration (D10); exclusion_rules (X2); primary_metric (X4); max_units (X5); seeds (X6)
<!-- mg-deviation-report:end -->
