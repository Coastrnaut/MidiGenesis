# Data Model: MG-1356

## StructuredResponse (provider result)

| Field | Type | Meaning |
|-------|------|---------|
| credentialReadMs | 64-bit integer, >= 0 | time the adapter spent reading its key for this request (all attempts for a failover decorator); 0 when no key was read |

Rules: used only to exclude the lookup from latency timers; never serialised, hashed (response hash unchanged), logged,
written to a transcript or shown.

## Audit record latency (`latency_ms`, unchanged field)

Meaning: provider time = measured span minus `credentialReadMs`, never below 0.

## Provider chain elapsed time (studio status)

Same rule for the Claude route; the compatible route keeps its transport-only figure.
