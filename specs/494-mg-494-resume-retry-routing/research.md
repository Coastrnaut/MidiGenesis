# Research: MG-494 Resume/retry routing

Sources S790..S794 (docs/research/source-register.md); notes in docs/round3/research/mg-494-resume-retry-routing.md.

## R1 - Is a re-sent request safe to repeat at the provider?

- **Decision**: No. A request whose outcome is unknown is never re-sent without a person's acknowledged choice; saved
  answers are always reused.
- **Rationale**: The Claude API error reference (S790, "HTTP errors", "Retries") documents timeouts (504,
  `timeout_error` also on 500) and states its SDKs retry failed requests by default up to two times; nothing on the
  page offers a client idempotency key for Messages. Stripe's idempotent-request design (S793) shows what a safe
  automatic retry requires - a server that recognises the retry by key and returns the saved result. Without that,
  only the client's durable record can avoid a duplicate.
- **Alternatives**: automatic retry of uncertain requests (rejected: possible duplicate charge, section 6 forbids
  hidden duplicates); client-side digest de-duplication without the provider (cannot know whether the provider ran it).

## R2 - Can a lost model answer be reproduced by asking again?

- **Decision**: No; a re-sent turn is marked as a new, possibly different answer.
- **Rationale**: S794 measured output variation across repeated runs of LLMs configured to be deterministic (accuracy
  up to 15 % apart, raw outputs rarely identical). The resumed loop therefore treats the saved answer as the only
  authority and labels a re-sent one.
- **Alternatives**: assume temperature 0 reproduces (rejected by S794).

## R3 - How must an interrupted tool loop be continued?

- **Decision**: Rebuild the conversation from saved turns; for every tool call of a saved answer send exactly one
  tool_result (saved, re-run when safe, or an is_error result saying the result was lost).
- **Rationale**: S791 ("Handling results from client tools"): the next request keeps earlier messages, adds the
  assistant content unchanged and a user message with one tool_result per tool_use "even if the tool failed"; results
  must immediately follow and come first. An is_error result is the documented way to report a failed tool.
- **Alternatives**: re-run every tool (rejected: a propose tool would stage a second candidate); drop the turn and ask
  again (rejected: pays twice).

## R4 - What makes a record durable at the moment the loop continues?

- **Decision**: One store transaction per record, committed before the next step.
- **Rationale**: S792 (SQLite atomic commit, section 1): a transaction either took full effect or none after a crash
  or power failure; the workspace store (MG-323) commits each write transaction this way, so a record is either fully
  present or absent.
- **Alternatives**: batch records per turn (rejected: a crash would lose a tool result that already had effects).

## R5 - Where does the money live for a factory-dispatched journal request?

- **Decision**: In the MG-485 ledger row only; the journal links it (migration 0006) and the chain adopts the
  pre-reserved row instead of reserving a second one.
- **Rationale**: the existing single-accounting rule of `RequestJournal::accountedMicros`; a second reservation by the
  chain's workspace-budget layer would be counted on top of the journal's own reservation.
- **Alternatives**: let the chain reserve and link afterwards (rejected: the journal intent must precede dispatch).

## R6 - Who retries?

- **Decision**: Exactly one retry owner per chain; with the MG-372 durable policy the in-memory MG-176/177 loop is off.
- **Rationale**: S790 notes SDK-style automatic retries; two nested retry loops multiply attempts (3 x 3) and the inner
  ones are invisible to the journal.
