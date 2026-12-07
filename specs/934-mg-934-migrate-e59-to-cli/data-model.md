# Data model: E59 migration (MG-934)

## steps.json (`mg.entry.steps/1`)

| field | type | rule |
|---|---|---|
| schema, run_id, entry | string | as MG-930; entry `E59` |
| context | object | `seeds`, `fallback_active`, `dry_run` |
| items | array | per reference or recorded plan: set (`songs` or provider), unit, cluster (recorded only), model, realise status (`observed`, `no_output`, `excluded:...`, `refused:...`), calls {snapshot, analyze} (MG-909 call numbers or null) |
| controls | array | per control: kind, song, seed, unit, path, calls {control, analyze} or status `no_reference_shape` |
| cards_call | integer or null | call number of `metrics card --all` |
| recorded | object | `absent_reason` (string or null), `excluded` [{set, unit, status}] |

## Item (internal)
set, unit, status (`observed`, `no_report`, `excluded:timeout`, `excluded:exit N`, `refused:exit N`, ...), values
{metric: value}, composite (number or null).

## Run files written by `entry analyze`
controls.json, per-metric.json (rows, summary.songs, recorded), result.json (outcome, primary, secondary,
secondaries, coverage, reason); with test overrides, `overrides` in result.json and manifest.json.
