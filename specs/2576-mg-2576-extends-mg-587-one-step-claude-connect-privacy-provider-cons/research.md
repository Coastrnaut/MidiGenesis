# Research: MG-2576

- Decision: the offer is MG-587's `selectNewestOpus` over the kept list. Rationale: one ordering rule (retired excluded,
  active before deprecated, newest release, list order). Alternatives: a new ordering (rejected: two rules would drift).
- Decision: loopback is `isLoopbackHost` from live_call_guard. Rationale: the same host rule the live-call guard enforces.
  Alternatives: a local list of names (rejected: duplicates the guard's rule).
- Decision: the reopen check takes the kept list as input and never fetches. Rationale: no request on reopen (AC-1).
  Alternatives: re-list models on reopen (rejected: sends a request before consent for this session).
- Decision: a missing kept list or a list without the saved model gives `old_route`. Rationale: the binding rule "a missing
  stored field takes the old route".
- Decision: declining holds the next AI step with `connect.saved_model_retired`. Rationale: no AI step runs on a retired
  model without the person knowing; the hold is reversible by connecting again.
