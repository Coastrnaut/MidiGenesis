# Research: MG-341 In-flight uncertainty

New source S557 (Claude API documentation, "Streaming messages"). Reused: S556 (Idempotency-Key draft), S084 (RFC 9110
idempotent methods), S554/S555 (process kill). Notes: docs/round3/research/mg-341-in-flight-uncertainty.md.

## Decision 1: Four user-visible outcomes plus terminal states

- Rationale: a streamed response ends with a `message_stop` event and errors such as `overloaded_error` can arrive in
  the middle of a stream (S557), so "response incomplete" is a real, distinct outcome from "no response known" (crash
  after dispatch) and "never sent" (intent only).
- Alternatives: a single "failed" state (rejected: hides possible charges and conflates never-sent with sent).

## Decision 2: No automatic resend; explicit, person-only retry with acknowledgement for billable requests

- Rationale: non-idempotent requests should not be retried automatically (S084); servers cannot be assumed to
  deduplicate (S556); section 6 requires explicit retry authorization and no hidden duplicate charges.
- Alternatives: auto-retry with backoff (rejected); retry the same attempt id (rejected: would blur which request was
  billed; a new linked attempt keeps both visible).

## Decision 3: Abandon never hides spend

- Rationale: a dispatched request may have been billed; its reservation keeps counting (MG-340 rules).

## Limits

No provider is queried for the fate of a request; process kill only; the UI is later work.
