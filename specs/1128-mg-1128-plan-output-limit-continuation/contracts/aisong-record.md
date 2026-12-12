# Contract: real_validation aisong (additions)

- `--plan-max-tokens N` (default 16000 claude / the role limit for local, capped at the model limit: 64000 / 32768) applies to every plan request;
  `--max-tokens N` applies to role requests only. A value above the model's known limit is refused before any send.
- `--dry-run yes` prices plan requests (1 + continuation + repair) with the plan limit.
- result.json gains the fields listed in data-model.md; no existing field changes. Exit codes unchanged.
- One code per stop (FR-007): `plan.failure_code` in result.json and the plan outcome hold the single plan code
  (`provider.max_tokens`, `provider.refusal`, `provider.pause_turn`, `provider.context_window_exceeded`,
  `budget.tokens`). The wire log `result` line is the transport record of the provider's answer and keeps the
  provider's own fields (`stop_reason`, and for an empty cut `failure_code: response.truncated`); count plan stops
  from result.json, or from wire lines with `role: plan` by `stop_reason`, never by adding both codes.
