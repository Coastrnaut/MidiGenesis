# Metrics

Metrics are explained estimates of measurable properties of a score: pitch and interval statistics, harmony,
voice leading, tension, rhythm, groove, texture, form, development, expression, audio preview, originality and
prompt adherence. They are not judgements of taste or quality. The registry holds <!--count:metrics-->118 metrics
(compared with the built `metric_tool` by the documentation checker); 39 of them form the frozen round-1 baseline.

| Page | Contents |
|---|---|
| [metric-catalog.md](metric-catalog.md) | Every registered metric: formula, units, target range, scope, confidence, when it is unknown, overlap, source (generated; `core.metric_baseline` fails when stale) |
| [metric-registry.json](metric-registry.json), [metric-schema-v1.json](metric-schema-v1.json) | Machine-readable registry and its schema |
| [round2-families.md](../lab/engineering/metrics-studies/round2-families.md) | The round-2 families in detail, with style interpretation |
| [baseline-audit.md](../lab/engineering/metrics-studies/baseline-audit.md) | Audit of the 39 baseline metrics (MG-257) |
| [calibration.md](calibration.md), [ranking.md](ranking.md) | Calibration bands and multiobjective ranking |
| [evaluation-view.md](evaluation-view.md) | The studio's Evaluation dock (self-similarity, tension and energy curves) |
| [preferences.md](preferences.md) | Optional local preference model |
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

The remaining registry metrics are computed by the analysis library and documented in
[metric-catalog.md](metric-catalog.md) and [round2-families.md](../lab/engineering/metrics-studies/round2-families.md).
