# Data model: MG-276

- **CurvePoint**: bar (0-based), value (optional; 0..1).
- **TrackBreakdown**: track (index), name (track name, else role), role, notes (count), metrics (MetricValue per breakdown id, in breakdown order).
- **EvaluationView**: bars, selfSimilarity (B x B, 0..1), tension (per bar), energy (per bar, 0..1, max 1 when any onset), breakdownMetricIds, tracks (tracks with notes), note.
- **CandidateDifference**: metricId, a, b (optional normalized values), delta (b - a when both known).
- Studio models: SimilarityHeatmapModel (B x B; Display "0.000", UserRole value, BackgroundRole heat colour, ToolTip "bars i / j: similarity v"), CurveModel (rows = bars; Bar, Tension (proxy), Energy (proxy)), TrackBreakdownModel (Track, Notes, metric ids), CandidateDiffModel (Metric, A, B, B - A).

Errors: `evaluation.unknown_metric`, `evaluation.unsupported_family`.
