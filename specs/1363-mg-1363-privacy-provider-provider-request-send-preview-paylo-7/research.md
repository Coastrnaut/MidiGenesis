# Research: MG-1363

- Decision: count transport calls with a counting scripted provider below `BudgetedProvider`. Rationale: the loop's own
  `providerCalls` cannot see a retry inside a lower layer. Alternatives: trust `providerCalls` (misses the planted fault).
- Decision: put the arm hold behind `RetryPolicy::holdNextAfterRateLimit`. Rationale: `maxRetries = 0` alone is an
  existing setting whose current behaviour (next send immediately) must stay. Alternatives: change maxRetries 0
  semantics (breaks stored policies).
- Decision: arm wait is the 429's `retryAfterMs` (`ProviderFailure`, `provider.h:146-153`); -1 means no header, recorded
  as 0 hold and "none". Alternatives: compute from x-ratelimit-reset headers (pacing from success headers is MG-1369).
- Decision: no rollover code change; assert `classOf` and the rollover log. Rationale: already correct on main.
