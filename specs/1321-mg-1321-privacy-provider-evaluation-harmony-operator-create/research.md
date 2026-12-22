# Research: MG-1321

## R1 Confirmed credit rejection before processing
- Decision: `failure.kind == SpendLimit && failure.httpStatus >= 400 && !usage.reported-with-tokens` and the code is not
  a key-ring local code (`keyring.*`, raised before sending by preflight or the hard stop, key_ring.cpp:757-766).
- Rationale: src/qt/claude.cpp:226-247 maps `billing_error`, `spend_limit` and "You have reached your specified..." to
  SpendLimit with the HTTP status; `keyRingCostWithoutUsage` (key_ring.cpp:505) already releases exactly this case as
  unbilled. A SpendLimit without an error status is kept reserved there (uncertain) and is not retried here.
- Alternatives: matching message text (fragile, rejected; the mapping already lives in the adapter).

## R2 Where the retry happens
- Decision: `CellRetryRunner` wraps `KeyRolloverProvider`; after attempt n it reads the session snapshot: the decorator
  has already called `creditExhausted`, so the ring's new active key is the candidate. The runner never picks a key
  itself; it only decides whether to resend on the key the ring chose.
- Rationale: one rollover rule (MG-871 decideRollover), announced once; the decorator keeps "one send, one call"
  (`core.r6_multikey_no_resend`).
- Alternatives: retry inside the decorator (breaks no_resend, rejected); the runner choosing the authorized key out of
  ring order (a second, competing rotation rule, rejected).

## R3 Eligibility
- Decision: candidate is eligible when live, not exhausted, credential present (`HasCredential`), terms recorded
  (MG-3528) and `remainingMicros() >= worst`; the preflight of the next send re-checks the same and can still refuse
  (that refusal is recorded as `refused`, never retried).

## R4 Bound
- Decision: max attempts = 1 + min(2, |authorized \ {attempt-1 key}|); counted from `cell_attempts` entries of the cell
  in the ledger, so a restart of the process does not reset it.

## R5 Uncertain attempts and replay
- Decision: an attempt whose failure class is Uncertain is recorded `uncertain` (the decorator keeps the worst case
  reserved, key_ring.cpp:506). Any later `send` for that cell id returns `keyring.retry_uncertain` before calling the
  decorator, until `resolveAttempt(cell, attempt, answered|not_billed)` (person) records the outcome. RateLimited is
  `refused` (class RefusedByProvider) and never retried or rotated.

## R6 Request content hash
- Decision: SHA-256 over a canonical JSON of the StructuredRequest (model, system, turns, outputSchema, tool definitions,
  maxTokens, temperature and the other settings) built in memory; equal bytes for a retry is asserted by comparing
  hashes (`keyring.retry_changed`).

## R7 Person-only actions
- Decision: CLI rows with `--i-authorize` (consistent with `--i-agree` of `studio consent record`); the session methods
  take an `actor` and refuse anything but `person` with `keyring.not_permitted`; MCP exposes no keys tool (search of
  src/mcp for keys tools: none), so role tools cannot reach them.
