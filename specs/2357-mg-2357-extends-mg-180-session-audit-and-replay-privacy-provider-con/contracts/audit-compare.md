# Contract: `studio audit compare A B --json` (read-only, song optional)

Exit 0 with `{"comparable":true|false,"reasons":[...],"runs":[{provider, provider_class, mock, model_requested, models_served,
effort, temperature, max_output_tokens, calls, failures, usage, usage_unreported_calls, latency_ms_total, outcome,
accepted_score_hash}, ...],"mock":bool}`.
Refusals: missing argument -> studio.usage.audit (exit 2); unreadable file -> studio.io.audit (exit 3). Never sends,
never prints transcript text. Not comparable is a result, not an error: exit 0 with `runs` empty. `reasons` field names: prompt_format, system_hash, brief_hash, tool_schema_hash,
output_schema_hash, budget, setup_unknown, contract_changed.
