# Research: MG-2998

- R1 Source of counts. Decision: the scored rows' `statuses` and `ok()`, the same rows the table prints. Rationale: the report can never disagree with the table. Alternative: rescoring (rejected: time and drift).
- R2 Failure condition. Decision: `MetricSpec::unknownWhen` verbatim (already in the registry for every metric). Rationale: no new text, no registry row.
- R3 Output form. Decision: a separate TSV behind `--coverage`. Rationale: the table and summary stay byte-identical; corpus statistics (which may feed CHART work) read the table, which does not change.
- R4 Ties. Decision: top reason by count, then by smaller text, deterministic.
