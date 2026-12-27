# Contract: MG-2304 options

## studio plan diff
- New flag `--melody-metrics` (boolean, default false). With it, the result adds `melody_metrics` (data-model.md).
  The output schema in the catalogue lists the block as optional. Without it the result is byte-identical.

## studio screen
- `--tracks NAMES` (comma-separated) and `--features LIST` (comma-separated: interval, contour, onset).
- With either, the report adds `restricted_to`; without both it is byte-identical.
- Errors as in data-model.md.

## Bundle export
- `BundleOptions.screenTracks`, `BundleOptions.screenFeatures` (default empty). Non-empty values give the same
  `restricted_to` block in `originality_screen.json`.
