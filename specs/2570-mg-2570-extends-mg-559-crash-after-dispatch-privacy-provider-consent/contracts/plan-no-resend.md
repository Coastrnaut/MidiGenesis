# Contract: plan request after a failed provider call (MG-2570)

- A failed provider call (ok = false) ends the provider attempts: exactly one call for it, whatever the attempt limit.
- Result: failure `plan.retries_exhausted`, message `provider call failed and was not resent: <failure>`.
- planWithFallback: algorithmic fallback, note `provider failed (<message>); algorithmic fallback` (announced).
- A reply that arrived but is not a valid plan: bounded repair re-request as before (MG-061).
