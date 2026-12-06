# Contract: E29 result (MG-787)

`analyze(ctx)` returns the runner result object:

- `outcome`: support | null | contrary | not_estimable (`not_run` comes from runner refusals only).
- `reason` (not_estimable, and every outcome with a design note), `coverage` (per brief x seed x arm status).
- `primary`: {metric, estimate (HL shift L - O), interval (95% percentile bootstrap), method, p_raw (one-sided,
  L above O), p_less, n_units (briefs), census_k, mde, mde_note}.
- `secondary`: {end_of_budget, evaluations_to_first, contrasts {L-R, L-G, L-S}, holm, guards {objective_seam_ids,
  guard_ids, per_arm}, faults, plan_level_by_construction, stop_rules_summary, repair_vs_resample_summary,
  recorded_plan_stratum}.
- Files in the run folder: traces.jsonl, anytime-curves.json, stop-rules.json, repair-vs-resample.json.
- Guard rule: no id in `guards.objective_seam_ids` appears in `guards.guard_ids`.
