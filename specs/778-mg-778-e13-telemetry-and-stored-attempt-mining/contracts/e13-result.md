# Contract: E13 result (MG-778)

Run: `python -I scripts/experiments/run_experiment.py E13 [--dev-bin DIR | --bin-root DIR] [--root DIR] [--out DIR]`.

result.json (runner schema) holds:

- `outcome`: support | null | contrary | not_estimable
- `reason` (null/contrary/not_estimable), `coverage` (not_estimable: [{source, path, present}] and the audit arm row)
- `primary`: {metric: "cap_hit_share", estimate, mde: "not_applicable: census of a frozen set", n_calls_with_result,
  by_provider_class: [class rows]}
- `secondary`: {refusals_by_provider, malformed_by_provider, stop_reasons, cost_by_provider_arm, usage_incomplete,
  rt_c12_1, too_few, audit_export, paper_comparison}
- `census_parity`: {ok, differences, by_source}
- No interval, no p, no prompt or reply text, no request id.
