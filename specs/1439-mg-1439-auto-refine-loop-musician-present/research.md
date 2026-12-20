# Research: MG-1439

- Decision: distance = mean absolute difference over bars with both values. Rationale: robust to scale, readable
  ("0.12 on average"); bars without pitched notes have no tension and are counted, not imputed. Alternatives: RMSE
  (penalises peaks more; less readable), DTW (re-times the curve; the drawn curve is per bar by definition).
- Decision: Pearson correlation between tension and onsets per bar, per candidate and pooled. Rationale: the AC asks for
  a descriptive per-bar correlation; undefined below 3 bars or with zero variance.
- Decision: a new verb `tension-rank` rather than a flag on an existing verb. Rationale: no existing verb takes several
  candidates and a curve. Alternatives: an MCP tool (out of scope per clarification 3).
- Decision: candidates as .mid or .mgproj (same loaders as `adherence`).
