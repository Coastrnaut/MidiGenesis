# Contract: served model held to the pin

- Applies only when the session audit's selection is `pinned` with a non-empty pin. Unpinned runs: unchanged.
- A successful reply whose `model` differs from the pin, or is empty: returned as `ok=false`, failure
  `connect.served_model_mismatch` (policy_refused, not retryable), message "this run is pinned to <pin>; the reply came
  from <served or none> and was not kept". Text, tool calls and content blocks are cleared.
- After it, every send of that audit is refused before the provider with the same code; nothing is resent.
- The audit record keeps `pin_held` false and the served id; no new field.
