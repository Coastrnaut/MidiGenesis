# Research: MG-372 Retry policy

Sources (registered S740-S742, note `docs/round3/research/mg-372-retry-policy.md`; read-only page fetches 2026-12-01).

## Decision 1: 429, spend limits and 529 are never retried automatically

- Decision: paused class (MG-493 choices). Differs deliberately from the official SDK default (S740 "Retries": the SDK
  retries 408, 409, 429 and >= 500 up to two times).
- Rationale: S740 "HTTP errors" says a spend-cap 429 keeps failing until access resumes and a user spend limit is
  answered 400; S742 calls retries selfish and harmful under overload (529). The plan forbids hidden duplicate
  charges and evading limits.
- Alternatives: SDK default with backoff (rejected: automatic repeats of possibly billed or limit-evading requests).

## Decision 2: a request whose outcome is unknown is ambiguous, never auto-retried

- Decision: client timeouts, 504 gateway timeouts, network errors after the dispatch mark and early-ended streams
  are ambiguous -> uncertain / response_incomplete, MG-341 explicit decision.
- Rationale: S741 section 9.2.2: a client should not automatically retry a non-idempotent request (POST) unless it
  knows the original was not applied. A Messages request is a POST that may have been processed and billed.
- Alternatives: retry timeouts like the SDK (rejected: possible duplicate charge without consent).

## Decision 3: bounded transient retries, one retry point, each a new attempt

- Decision: 500/502/503/408 and DNS failures (provably unsent) retry automatically up to 3 attempts per chain (hard
  maximum 6 including explicit retries); the retry happens only at this durable layer (the chain's in-memory MG-176
  loop keeps its existing policy; hosts that use this policy configure the chain without automatic retries).
- Rationale: S742 recommends limiting retries and retrying at a single point in the stack to avoid amplification;
  S740 documents two retries (three attempts) as the official default and the `x-should-retry` hint.
- Alternatives: token bucket (rejected for now: per-task bound plus the budget already bound total spend).

## Decision 4: accounting

- Decision: reuse the journal's `countedMicros` rules; proven-unsent failures are recorded with known zero usage.
- Rationale: conservative accounting for anything that may have reached the provider (autocreator section 6).
