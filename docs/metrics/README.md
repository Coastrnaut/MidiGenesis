# Metrics

Metrics are explained estimates of measurable properties of a score: pitch and interval statistics, harmony,
voice leading, tension, rhythm, groove, texture, form, development, expression, audio preview, originality and
prompt adherence. They are not judgements of taste or quality. The registry holds <!--count:metrics-->118 metrics
(compared with the built `metric_tool` by the documentation checker); 39 of them form the frozen round-1 baseline.

| Page | Contents |
|---|---|
| [metric-catalog.md](../lab/reference/metrics/metric-catalog.md) | Every registered metric: formula, units, target range, scope, confidence, when it is unknown, overlap, source (generated; `core.metric_baseline` fails when stale) |
| [metric-registry.json](metric-registry.json), [metric-schema-v1.json](metric-schema-v1.json) | Machine-readable registry and its schema |
| [round2-families.md](../lab/engineering/metrics-studies/round2-families.md) | The round-2 families in detail, with style interpretation |
| [baseline-audit.md](../lab/engineering/metrics-studies/baseline-audit.md) | Audit of the 39 baseline metrics (MG-257) |
| [calibration.md](../lab/reference/metrics/calibration.md), [ranking.md](../lab/reference/metrics/ranking.md) | Calibration bands and multiobjective ranking |
| [evaluation-view.md](../lab/reference/metrics/evaluation-view.md) | The studio's Evaluation dock (self-similarity, tension and energy curves) |
| [preferences.md](../lab/reference/metrics/preferences.md) | Optional local preference model |
| [validity-study.md](../lab/engineering/metrics-studies/validity-study.md) | Metric validity study design (no human ratings collected) |

## Analyze a file

`midigenesis analyze` reports the baseline metrics with an explanation each, a composite score against a genre
weight profile and the hard gate (structural validity). Unknown metrics are left out of the composite, never counted
as zero.

```console mg-verify
$ midigenesis analyze samples/cool_jazz_sketch.mid --weights jazz
"composite": {
...
"profile": "jazz",
...
"hardGatePassed": true,
"metrics": {
...
"harmony.scale_alignment": {
```

By default `analyze` reports the 39 baseline metrics. `midigenesis analyze FILE --all` reports every metric of the
registry instead (one entry per catalogue metric, same entry shape: value, unknown, confidence, explanation; keys in
sorted order) and adds `metricCount`, the number of entries; the composite, song blocks and hard gate are the same as
without `--all`. The metrics are documented in [metric-catalog.md](../lab/reference/metrics/metric-catalog.md) and
[round2-families.md](../lab/engineering/metrics-studies/round2-families.md).
