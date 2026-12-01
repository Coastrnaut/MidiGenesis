# Research: MG-340 Request intent journal

New source S556 (IETF draft "The Idempotency-Key HTTP Header Field", -09). Reused: S084 (RFC 9110 methods), S071/S400
(Anthropic API errors), S553/S554/S555 (crash testing), S459. Notes: docs/round3/research/mg-340-request-intent-journal.md.

## Decision 1: Write-ahead intent, then a separate committed dispatch mark

- Rationale: POST is not idempotent and a client that loses the response cannot tell whether the request took effect
  (S556 section 1, S084). Recording intent before sending, and a separate "dispatched" mark committed before the send,
  splits restart cases into "certainly never sent" (intent) and "possibly sent" (dispatched).
- Alternatives: one mark after sending (rejected: a crash before it hides a billed request); no journal (rejected).

## Decision 2: No duplicate dispatch via compare-and-set on the attempt state

- Rationale: the transition intent -> dispatched happens once in a committed transaction; any later dispatch of the same
  attempt fails. A retry is a new attempt linked by retry_of, only by explicit choice (MG-341).
- Alternatives: idempotency keys sent to the provider (S556 describes the pattern; not assumed for Claude or local
  servers, so not relied on; recorded as a future option).

## Decision 3: Permit type as the only way to send

- Rationale: making the sender's input obtainable only from a committed dispatch mark turns "no request without recorded
  intent" into a type-level rule for future provider wiring.

## Decision 4: Budget recomputed from durable rows

- Rationale: section 6 (budgets persisted across restart; conservative reservation for uncertain outcomes; unknown usage
  labelled unknown).

## Limits

No real provider is contacted; exactly-once delivery is not claimed; process kill only.
