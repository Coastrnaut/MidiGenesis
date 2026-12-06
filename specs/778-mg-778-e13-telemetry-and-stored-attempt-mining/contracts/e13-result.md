# Contract: E13 result (MG-778)

Run: `python -I scripts/experiments/run_experiment.py E13 [--dev-bin DIR | --bin-root DIR] [--root DIR] [--out DIR]`.

result.json (runner schema) holds:

- `outcome`: support | null | contrary | not_estimable
- `reason` (null/contrary/not_estimable), `coverage` (not_estimable: [{source_path, present}] per absent source and an {arm: audit_export, ran, detail} row)
- `primary`: {metric, estimate (pooled cap-hit share over call records with a result), mde: "not_applicable: census
  of a frozen set (no interval, no p)", cap_stops, n_calls_with_result, by_provider_class: [{provider, class, calls,
  with_result, cap_stops, cap_share, refusals, malformed, usage_incomplete, stop_reasons{}, labels[], by_source{}}]}
- `secondary`: {refusals_and_malformed_by_provider, usage_incomplete {"provider|class": [incomplete, calls]},
  cost_by_provider_class [{provider, class, n, input_tokens, output_tokens, usd_recorded, usd_unknown, wall_ms_median,
  wall_ms_total, wall_ms_unknown}], rt_c12_1 (the loader census output_caps), too_few [{provider, class, calls}],
  audit_export {ran, calls, fields{}}, paper_comparison {made, differences}, basis, records_total}
- `census_parity`: {ok, differences [{source, kind, table, census}], by_source {source: {kind: [table, census]}}}
- No interval, no p, no prompt or reply text, no request id.
