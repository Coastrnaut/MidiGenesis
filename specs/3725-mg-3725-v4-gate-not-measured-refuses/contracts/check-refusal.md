# Contract: `target check` v4 gate refusals

- `v4.gate[i].status` is never `not_measured`; a gate the rules do not configure is `not_configured` (no refusal);
  an unmeasured configured gate is `{"status": "fail", "detail": "<reason>_not_measured"}`.
- `v4.reasons` lists `<reason>_not_measured` for each; `v4.gate_value` 0; `v4.chart` 0; exit 5.
- `v1` rows, `target score` and `editGates` are unchanged. Schema `mg.target.check/1`.
