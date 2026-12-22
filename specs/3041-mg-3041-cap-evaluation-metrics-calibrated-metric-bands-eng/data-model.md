# Data model: MG-3041

RoleSong: `role` (roleName), `parts` (track names in score order), `notes` (int), `song` (Composition: the input with `tracks` filtered to that role; every other field copied). Built only for roles with at least one track; order = TrackRole order. A role whose tracks have no notes is kept with notes 0 (its metrics come out unknown).

ListedMetric: `id`, `value` (double, 0..1), `unknown` (bool), `confidence`, `explanation`. `listedMetricValues(c)` = for each `registryReport(c).values` entry in order, replaced by the `computeMetricsLegacyV1(c)` entry of the same id when there is one.

byRole JSON entry: {role, parts, notes, rules: "default", metricCount, metrics: {id: {value, unknown, confidence, explanation}}} - the same entry shape and key order as `metrics` under `--all`.
