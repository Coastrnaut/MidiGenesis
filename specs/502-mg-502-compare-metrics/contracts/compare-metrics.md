# Contract: compare metrics (`midigenesis/orchestration/compare_metrics.h`, namespace `mg::orch`)

- `compareCandidateMetrics(song, request)` -> `MetricComparison`. Errors: orch.compare.count (0 or more than 8),
  orch.compare.duplicate, orch.compare.metric (not a registered symbolic metric), orch.compare.base (base version token
  differs from the record), cand.* (unknown or damaged record), ws.blob.*, ws.service.*, ws.store.*. Writes nothing.
- `MetricComparison::toJson()` (schema `mg.metric.comparison/1`, includes the fingerprint), `text()` (readable table with
  the disclaimer, unknowns spelled "unknown"), `MetricComparisonRow::text()`.
- No member of the result is an aggregate or quality score.
