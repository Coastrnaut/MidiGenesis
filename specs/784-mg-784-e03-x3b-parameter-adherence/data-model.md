# Data model: MG-784

- **Cell**: `{param, level, song, seed, status: observed|refused|no_output|excluded:<reason>, sha256, value}`.
- **Unit**: `{param, song, rho, undefined (bool), dead_zones: [{seed, levels: [a, b]}], probe (bool)}`.
- **per-song.json**: `{units: [Unit], params: {param: {median_rho, interval, dead_zone_share, no_effect_share}}}`.
- **Result**: `outcome`, `primary {metric, estimate, interval, interval_method, p_raw, test, sided, n, mde, mde_unit,
  by_param}`, `secondaries [{id, p_raw, ...}]`, `secondary {dead_zones, rt_c16_2, interaction, undefined_rho}`,
  `coverage` (unobserved cells), `reason` when null, contrary or not_estimable.
