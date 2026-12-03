# Data model: MG-607 results

## connect result.json
`command`, `approval`, `mock`, `note`, `key {masked, length}`, `claude {connected, error_code, error_kind, pages,
requests, models_listed, selected {id, display_name, line, created_at, is_opus}, derived, notices, consent_recorded,
credential {target_scope, stored, deleted, verified_absent}}`, `local {url, state, requests, probed, offer {id,
display_name, loaded_context, max_context, tool_use}, derived_local {context, max_output, timeout, tools, origin},
derived, not_offered [{id, note}]}`, `transport_attempts_delta`.

## aisong result.json
`command`, `approval`, `mock`, `note`, `provider`, `model`, `brief`, `plan {status, provenance, real_path ok|failed,
failure_kind, failure_code, reasons}`, `adoption {session, readied}`, `generation {status, error, steps, provider_calls,
per_role_calls {role: n}, tool_calls_by_name {name: n}, tool_loops, proposals {total, staged, approved, refused,
not_staged}, usage {input, output}}`, `final {revision, score_hash, bars, tracks, notes, metrics {known, unknown,
families}}`, `wall_ms`, `wire`, `wire_log_totals`, `checkpoint`, `price_source`, `transport_attempts_delta`.

## Spend file / wire log / checkpoint
Unchanged formats of real_validation (dispatch / result / refused / uncertain_not_resent lines).
