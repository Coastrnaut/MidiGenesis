# Contract: role outcomes in the aisong run record (additive)

- `generation.role_outcomes[]`: the fields of data-model.md RoleOutcome.
- `generation.truncated_by_role`, `generation.fallback_by_role`: role -> count (only roles with a count above 0).
- `generation.roles_truncated`, `generation.roles_fallback`: counts of outcomes.
- `generation.all_roles_answered` = roles_fallback == 0; `generation.all_roles_model_written` = all_roles_answered and
  every outcome's source is `model`; `generation.fallback_announced` = roles_fallback > 0 and one warning per fallback.
- `final.all_roles_model_written` (same value); top-level `warnings[]`: `offline fallback (announced): role <role>: <reason>`.
- `wire_log_totals.results_truncated`, `results_context_exhausted` (distinct result ids), `results_truncated_by_role`.
- Exit codes unchanged.

# Contract: mg_oracle_q11

`mg_oracle_q11 <result.json> <wire.jsonl>` prints `q11: pass` (exit 0) or `q11: fail <reason>` (exit 1); usage
errors exit 2. Pass only when every FR-008 condition holds; anything missing or unreadable fails.
