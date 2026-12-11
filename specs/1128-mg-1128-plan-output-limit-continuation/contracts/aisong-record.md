# Contract: real_validation aisong (additions)

- `--plan-max-tokens N` (default 16000 claude / 8192 local, capped at the model limit) applies to every plan request;
  `--max-tokens N` applies to role requests only. A value above the model's known limit is refused before any send.
- `--dry-run yes` prices plan requests (1 + continuation + repair) with the plan limit.
- result.json gains the fields listed in data-model.md; no existing field changes. Exit codes unchanged.
