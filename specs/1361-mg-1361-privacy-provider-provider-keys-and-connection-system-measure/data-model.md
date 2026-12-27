# Data Model: MG-1361

## Offline probe report (extended)
- `max_gap_ms`: number; largest time between two completed samples.
- verdict `observer_too_coarse` (exit 2) when `max_gap_ms > 10` and no violation.

## DerivedParameters.timeoutSeconds (Claude rule)
- value `clamp(60 + requestOutputTokens / 30, 120, 600)`; source Default; Override kept.

## CapabilityCheckResult
- `schema`, `tools`: "supported" | "rejected" | "unknown" | "declared"
- `requests`: 0 or 1
- `reason`: plain words when not supported
- Refusal code `capability.not_approved` (0 requests).

## Run/audit record
- `capability_probe`: "not_probed" (unchanged default) | "probed"
- `capability_results`: {schema, tools}; present only when probed.
