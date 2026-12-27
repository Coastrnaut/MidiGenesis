# Data model: MG-2304

## melody_metrics (plan diff result, only with --melody-metrics)
- `seed` integer (the preview seed)
- `rows[]`: `metric` (registry id, category melody, registry order), `before` number|null, `after` number|null,
  `delta` number|null (after - before; null when either side is unknown), `unknown_before` bool, `unknown_after` bool.
  Values are the normalized `MetricValue.value`.

## restricted_to (screen report, only when a restriction is set)
- `tracks[]`: candidate track names as given (exact, case-sensitive, unique, 1..32 names, each 1..128 bytes).
- `features[]`: subset of `interval`, `contour`, `onset` (all_voice only), unique, in the given order.

## Errors (engine codes; `studio screen` wraps them as `studio.validation.source` with the code in brackets)
- `screen.tracks`: empty list, duplicate or over-long name.
- `screen.unknown_track`: a name not in the candidate (message names it).
- `screen.no_pitched_track`: only drum or percussion tracks named.
- `screen.features`: unknown or duplicate feature; `screen.features_mode`: features outside all_voice.
