# Data model: MG-2704

- **DupControlsReport**: schema `mg.album.duplicates.controls/1`, version `mg-2704/1`; `palette[]`, `baseline`, `probes[]`,
  `miss_rates`, `mask[]`, `unrelated_copy`, `statement`, `key_note`.
- **PaletteRow**: `a`, `b` (album ids), `shared[]`, `only_a[]`, `only_b[]` (GM programs, ascending), `drums_a`, `drums_b`
  (bool), `overlap` (number 0..1 or null).
- **Baseline**: per representation (`interval`, `contour`, `onset`): `count`, `median`, `max` (number or null).
  `flag_margins[]`: `a`, `b`, `kind`, `representation`, `value`, `margin` (number or null).
- **ProbeRow**: `song`, `kind` (`transpose` | `time_scale` | `mode_change`), `outcome` (`caught` | `missed` |
  `probe_unchanged` | `not_applicable`), `flags[]` (`kind`, `representation`), `reason` (when not_applicable).
- **MissRate**: per kind `count`, `missed`, `rate` (null when count 0). probe_unchanged counts as missed.
- **MaskRow**: `song`, `removed`, `inside`, `mask_exact`.
- **UnrelatedCopy**: `outcome` (`caught` | `missed` | `not_applicable`), `source`, `target`, `track`, `span` (label, bar,
  bar_last), `reason`.
Validation: all arrays in album order; numbers rounded to 6 places; deterministic.
