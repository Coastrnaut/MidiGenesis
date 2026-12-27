# Research: MG-2990

- R1 Recorded revision. Decision: the revision of the findings view (MG-2526 `FindingsView::revision`). Rationale: findings records hold no revision of their own; MG-2526 already binds navigation to the view's revision.
- R2 Fact = cited notes. Decision: presence by note id. Rationale: MG-472 says nothing is recomputed; re-measuring a metric would be a new measurement claim.
- R3 History walk. Decision: first-parent history, capped at 500. Rationale: `history` and `historyFrom` page 1..1000 versions; a cap keeps the cost bounded and is stated in the status.
- R4 CHART: no metric is read or changed.
