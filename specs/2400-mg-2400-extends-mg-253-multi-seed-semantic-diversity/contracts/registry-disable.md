# Contract: registry disable with a reason

- `disable(id, reason)`: `registry.unknown` for an unknown id; `registry.bad_reason` for an empty or whitespace-only reason; else the strategy is disabled and the reason stored.
- `setEnabled(id, true)`: enables and clears the reason. `setEnabled(id, false)`: unchanged behaviour, reason empty.
- Diversity report line per disabled strategy: "  - `ID` (disabled: REASON)" or "  - `ID` (disabled: no reason recorded)".
