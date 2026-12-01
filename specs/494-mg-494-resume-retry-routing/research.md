# Research: MG-494 Resume/retry routing

New sources S790..S792 (docs/research/sources.json, docs/research/source-register.md); reused S740 (Claude API errors),
S556 (idempotency-key header draft), S631 (Claude handle tool calls), S459/S651 (SQLite atomic commit), S744 (event
sourcing). Notes: docs/round3/research/mg-494-resume-retry-routing.md. Pages already registered were re-read on
2026-12-01 and are cited by their existing IDs (no duplicate entries).

## R1 - Is a re-sent request safe to repeat at the provider?

- **Decision**: No. A request or loop turn whose outcome is unknown is never re-sent without a person's acknowledged
  choice; saved answers are always reused.
- **Rationale**: The Claude API error reference (S740, "HTTP errors", "Retries") documents timeouts (504, and
  `timeout_error` with other statuses) and SDK retries; it offers no client idempotency key for Messages and says
  nothing about billing of failed requests. Stripe's idempotent requests (S791) show what a safe automatic retry needs:
  the server recognises the retry by a client key and returns the saved result. The IETF idempotency-key draft (S556)
  is the general form. Without that, only the client's durable record can avoid a duplicate.
- **Alternatives**: automatic retry of uncertain requests (rejected: possible duplicate charge; section 6 forbids
  hidden duplicates); client-side digest de-duplication (cannot know whether the provider ran it).

## R2 - Can a lost model answer be reproduced by asking again?

- **Decision**: No; a re-sent turn is a new answer, marked as such (`resent_after_unknown`, `new_answer`).
- **Rationale**: S790 (Atil et al.) measured output and accuracy variation across repeated runs of LLMs configured to
  be deterministic. S744 (event sourcing, "External Queries") records external answers because a replay may get a
  different one. The resumed loop therefore treats the saved answer as the only authority.
- **Alternatives**: assume a deterministic setting reproduces the answer (rejected by S790).

## R3 - How must an interrupted tool loop be continued?

- **Decision**: Rebuild the conversation from saved turns; for every tool call of a saved answer send exactly one
  tool_result (saved, re-run when safe, or an is_error result saying the result was lost).
- **Rationale**: S631 ("Handling results from client tools"; "Handling errors with is_error"): the next request keeps
  the earlier messages, adds the assistant content unchanged and one tool_result per tool_use, even when the tool
  failed. S792 (Temporal event history, "What is a Side Effect?"): a recorded side effect is not executed again on
  replay; its recorded result is returned.
- **Alternatives**: re-run every tool (rejected: a propose tool would stage a second candidate); drop the turn and ask
  again (rejected: pays twice).

## R4 - What makes a record durable at the moment the loop continues?

- **Decision**: One store transaction per record, committed before the next step.
- **Rationale**: S459/S651 (SQLite atomic commit, section 1): a transaction either took full effect or none after a
  crash or power failure.
- **Alternatives**: batch records per turn (rejected: a crash would lose a tool result that already had effects).

## R5 - Where does the money live for a factory-dispatched journal request?

- **Decision**: In the MG-485 ledger row only; the journal links it (migration 0006) and the chain adopts the
  pre-reserved row instead of reserving a second one.
- **Rationale**: the single-accounting rule of `RequestJournal::accountedMicros`; a second reservation by the chain's
  workspace-budget layer would be counted on top of the journal's own reservation.
- **Alternatives**: let the chain reserve and link afterwards (rejected: the journal intent must precede dispatch).

## R6 - Who retries?

- **Decision**: Exactly one retry owner per chain; with the MG-372 durable policy the in-memory MG-176/177 loop is off.
- **Rationale**: S740 ("Retries") documents SDK-level automatic retries; nested retry loops multiply attempts (S742)
  and the inner ones are invisible to the journal.
