# Contract: style bands (MG-661)

## Frozen file `docs/lab/engineering/rounds/round6/style-bands-sources.json`
Schema `mg.style_bands_sources.v1`; fields per data-model.md. Any other schema value -> `style_band.bad_file`.

## Loader codes (first failing check wins, fixed order)
| Code | Condition |
|------|-----------|
| style_band.bad_file | not JSON, wrong schema, `sources`/`mapping`/`bands` not arrays (no partial set) |
| style_band.missing_citation | empty source_key, measure, quote or locator |
| style_band.source_not_listed | band source_key not in `sources` |
| style_band.unmapped_measure | no mapping row (source_key, measure, metric_id) |
| style_band.measure_mismatch | mapping row has definition_match false |
| style_band.bad_range | non-finite, low > high, outside 0..1, or unregistered metric |
| style_band.duplicate | second band for the same (style, metric_id) |

## Diagnosis JSON
```json
{"style":"pop_rock","labels":["soft reference, not quality","loop-vs-form discrimination: unvalidated"],
 "note":"","entries":[{"metric_id":"...","value":0.5,"low":0.4,"high":0.6,"status":"within","deviation":0,
 "penalty":0,"source_key":"...","measure":"...","locator":"..."}]}
```

## Genre review JSON
Every target gains `"soft": true|false`; band targets have id `band:<metric id>`, `advisory: true`, `soft: true`.
Missed `metric:*` and `band:*` targets carry deviation > 0 and penalty = min(1, deviation / 0.25).
