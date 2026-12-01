# Contract: comparison journey fingerprint (MG-511)

Header `include/midigenesis/orchestration/comparison_journey.h` (mg::orch), mg_core.

| Function | Effect | Errors |
|---|---|---|
| `captureJourney(service, task, sessionLabel, viewKeys)` | reads only (works read-only) | ws.store.*, cand.* |
| `journeyDifferences(a, b)` | pure; empty when equal | - |

Guarantees: two captures of an unchanged song are equal; any change to a candidate's bytes, a decision, a branch, an
annotation, a preference, a revision request, a rejection, an origin or a listed view preference makes them differ.
