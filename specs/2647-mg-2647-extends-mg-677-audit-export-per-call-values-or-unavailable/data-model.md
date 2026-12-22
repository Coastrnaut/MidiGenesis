# Data Model: MG-2647 part 1

## Exported call (added keys)
- `capability_fingerprint`: "mg.capfp/1:<hex>" | "none" | "unknown".
- `app_version`: string (redacted) or "unknown".
- `selection`: none | pinned | newest | best_available. `pin_held`: bool.
- `unavailable`: array of field names, fixed order model, millis, usd, tokens, stop_reason_raw, effort_sent, runtime,
  weight_format, quantisation, capability_fingerprint, app_version; empty when everything is known.
