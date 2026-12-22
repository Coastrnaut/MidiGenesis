# Contract: served model held to the pin

- Applies to every Claude chain whose model is the pinned model of the settings (`ClaudeConfig::pinnedModel` equals
  `model`); the factory marks its audit as pinned. Other runs: unchanged.
- An ok reply whose `model` is another id: `ok=false`, `connect.served_model_mismatch`, naming the pin and the served id.
  An ok reply with no `model`: `connect.served_model_not_reported`. Both policy_refused and not retryable. Text, tool
  calls and content blocks are cleared; the usage stays, because the call was billed.
- After it every send of any chain of the same window for that pin is refused before the provider with the same code;
  nothing is resent. A successful Connect (`ProviderFactory::clearPinStops`) ends the stop; another pin has its own.
- The audit record keeps `pin_held` false and the served id; its word is "not held" or "not reported" (MG-1331).
