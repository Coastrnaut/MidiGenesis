# Research: MG-2420

- R1 Opt-in extension block. Decision: separate `extended` route. Rationale: `validity_tool check` compares the committed report byte for byte (validity_tool.cpp:98-106). Alternative: bump `kReportVersion` (rejected: rewrites a committed record).
- R2 Strata = prompts. Decision: prompts of the MG-286 benchmark JSON (`c["prompt"]`, metric_validity.cpp:495). Alternative: seeds (seeds are resampling units, not difficulty groups).
- R3 Mean within-stratum rank. Decision: mid-ranks, mean across strata. Rationale: insensitive to one stratum's scale. Alternative: median of per-stratum z-scores (needs variance per stratum; small n).
- R4 Per-track rhythm via MG-272 track slices. Decision: reuse `localizeMetric`. Rationale: unchanged definition. CHART: not read by the validity report; no ruling needed for the diagnostic.
