# Data model: MG-819

- **Re-targeted brief**: the R6-004 sidecar (`midigenesis.r6.brief_targets.v1`) with `hints.genre` = preset id.
- **Cell**: `{preset, brief, seed, status: observed|excluded:<reason>|no_genre_block, used, announced, silent, pass}`.
- **per-preset.json**: `[{preset, cells, observed, pass, pass_rate, announced, silent, below_default}]` plus
  `{default, default_pass_rate, presets_expected: 23, presets_found}`.
- **Result**: `outcome`, `primary {metric, estimate (silent fallbacks), silent_cells[], mde: "not_applicable: ..."}`,
  `secondary {per_preset, below_default[], announced_total, deviation?}`, `coverage[]`.
