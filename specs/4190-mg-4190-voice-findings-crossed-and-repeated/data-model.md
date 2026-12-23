# Data Model: MG-4190

## MetricFinding (unchanged)

rule_id, metric, tracks, voices, bar, beat, tick, witness.

## CountedPlace (new, in MetricReport.counted)

- finding: a MetricFinding with the same fields as it would have had as a finding (rule id, place, parts, witness)
- mark: one of `crossed_parts`, `repeated_then_resolved`, `repeated`

Rules: every CountedPlace is a place the version-1 formula counts; for each metric,
(findings + counted) / observations == the v1 raw value; a song has a CountedPlace only for a crossing that is not
parallel by part (R1) or a leading tone followed by the same pitch (R3). Sorted as findings are (tick, rule id, voices,
tracks).

## MetricReport

findings (real ones), counted (new), observations (unchanged).
