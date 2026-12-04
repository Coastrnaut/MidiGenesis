# MG-494 Resume/retry routing: research notes

Round 3 research note. New sources S790-S792, read live on 2026-12-01 as read-only page fetches (register:
`docs/lab/engineering/research/sources.json`, `docs/lab/engineering/research/source-register.md`). Reused without new entries (pages re-read on
2026-12-01): S740 (Claude API errors), S556 (idempotency-key header draft), S631 (Claude handle tool calls), S651
(SQLite atomic commit), S744 (event sourcing).

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S790 | Atil et al., Non-Determinism of "Deterministic" LLM Settings | Abstract | Repeated runs with deterministic settings gave different outputs; accuracy varied up to 15 % between runs. | A re-sent turn is a new answer; saved answers are the only authority on resume. | Assume reproducible answers and re-ask silently. | `resume_routing_scenario.h` toolLoopMatrix: `resentAfterUnknown` only after the person's retry. |
| S791 | Stripe, Idempotent requests | Idempotent requests | A client key lets the server return the saved result of a retried request. | Without a server key only the client's durable record prevents paying twice, so unknown outcomes go to the person. | Client-side digest de-duplication. | toolLoopMatrix decision-needed path; linkedCharge. |
| S792 | Temporal, Events and Event History | What is an Event History?; What is a Side Effect? | An append-only durable history lets work resume; a recorded side effect is not re-executed on replay. | One record per loop step, replayed on resume; a lost state-changing tool result is answered with an error instead of running twice. | Restart the loop; checkpoint once per loop. | toolLoopMatrix at all 14 interruption points; `test_resume_routing_sqlite`. |
| S631 | Claude, Handle tool calls (reused) | Handling results from client tools; Handling errors with is_error | One tool_result per tool_use in the next user message, also for failed tools. | The "result lost" substitute keeps the conversation valid. | Drop the call. | toolLoopMatrix lost-result case. |
| S740 | Claude API errors (reused) | HTTP errors; Retries | Timeouts and SDK retries are documented; billing of failed requests is not. | Charge unknown outcomes conservatively; one retry owner per chain. | SDK-style nested retries. | `test_provider_factory` durablePolicyOwnsRetries. |

Design notes: the MG-174 loop gained optional journal hooks; without a journal it is unchanged. The durable loop writes
`toolloop.*` events on the task (ids, codes and blob hashes only) and stores answers and tool results as local blobs of
kind `response`. A failure that provably sent nothing (consent, budget, policy) leaves the turn sendable; a sent failure
finishes the loop. The provider factory gains `RetryOwner::DurablePolicy` (zero in-pipeline retries; nested retries
refused) and reservation adoption, so a journal request linked to its MG-485 ledger row is charged once; the MG-372
caller loop links every attempt when given a ledger binding. Budget renewal opens a new period; a provider switch goes
through the MG-360 assignment history and waits for unknown outcomes to be decided.

Limitations: scripted mock providers only; no real Claude or Qwen call was made, so nothing here shows how a real
provider bills interrupted requests. A crash between the ledger reservation and the journal intent leaves an open
reservation that recovery charges conservatively. Repeat safety of tools is declared by the caller (read/analyze).
