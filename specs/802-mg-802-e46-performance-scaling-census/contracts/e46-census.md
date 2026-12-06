# Contract: E46 analysis result (MG-802)

- `outcome` in support | not_estimable; not_estimable names the void cause (census, cell, stage or catalog).
- `primary`: `{metric, estimate (pipeline slope, census 1), range [min, max], n_units 35, mde: "not_applicable: ..."}`;
  no p, no interval.
- `secondary.labels.load` = "single-process timings taken without load control"; host and build copied from the report.
- `secondary.slope_above_1`: stages with slope > 1.0 in both censuses (listed only; never decides the outcome).
- Unmeasurable secondaries: `{status: not_estimable, reason}`.
- Studio calls only: `--help`, `bench run --params ...`.
