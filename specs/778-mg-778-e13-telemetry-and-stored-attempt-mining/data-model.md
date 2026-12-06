# Data model: MG-778 (E13)

- Loader record (R6-220, read-only): id, kind (cell/call/stage/session), source, provider, model, date, label, arm,
  status, stop_reasons[], input/output tokens, millis, usd, grade, reason.
- Class row: provider, class, calls, with_result, cap_stops, cap_share, refusals, malformed, stop_reasons{},
  usage_incomplete, labels[] (recorded model and date).
- Cost row (per provider and arm): input_tokens, output_tokens, usd, wall_ms_median, wall_ms_total, n.
- Parity: {source: {kind: [analysis count, census count]}}, census_parity bool, differences[].
- Audit completeness: calls, fields {name: share non-empty}.
- Result (`result.json` via the runner): outcome support|null|contrary|not_estimable, primary {estimate, mde,
  by_provider_class}, secondary {...}, coverage[] (not_estimable), reason.
