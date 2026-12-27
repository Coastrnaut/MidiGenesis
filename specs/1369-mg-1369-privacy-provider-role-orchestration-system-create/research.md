# Research: MG-1369

## R1 Which headers
- Decision: Claude `anthropic-ratelimit-requests-remaining`, `-requests-reset` (RFC 3339 time),
  `-tokens-remaining`, `-tokens-reset` (the combined token family; `-input-tokens-*`/`-output-tokens-*` are read
  only when the combined pair is absent). Compatible: `x-ratelimit-remaining-requests`, `-reset-requests`,
  `-remaining-tokens`, `-reset-tokens` (a duration such as "1s", "6m0s", "250ms", or seconds as a number).
- Rationale: these are the documented families of the two adapter kinds.
- Alternatives: `retry-after` only: already handled on errors, says nothing before a 429.

## R2 Where the reading lives
- Decision: an optional `RateLimitReading` on `StructuredResponse`, filled by the adapters, read by
  `BudgetedProvider::recordResult`. Absolute reset times are turned into "ms from receipt" by the parser using the
  response `date` header when present, otherwise the local clock; the budget layer stores `receivedAt + resetIn`
  on its own clock.
- Rationale: the budget layer is Qt-free and already sees every response; it uses the injected `BudgetClock`, so tests
  run on a fake clock.

## R3 Worst case for the token check
- Decision: `estimateInputTokensUpperBound(req) + max(req.maxTokens, 0)`, the same figure the preflight uses.
- Alternatives: input only: underestimates calls with large outputs.

## R4 429 with pacing on
- Decision: in `sendOnce`, when `limits_.paceFromHeaders` and the failure is `RateLimited`, return without calling
  `decideRetry`; the message gets "; the provider asks to wait <n> s; not sent again" (or "no wait given").
- Rationale: FR-005; the key ring never switches on 429 already (MG-493), so no key-ring change.

## R5 Validation
- Decision: validation stays as it is (the clarification says the retry count is ignored while header pacing is on),
  and `stricterLimits` takes the OR of the two flags (on is stricter).
- Alternatives: refusing header pacing together with a retry count above 0: would break callers that set a count
  for other failure kinds.
