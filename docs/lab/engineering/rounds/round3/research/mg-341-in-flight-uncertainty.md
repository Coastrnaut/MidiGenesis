# MG-341 In-flight uncertainty: research notes

Round 3 research note (one file per feature). New source S557 is registered in docs/lab/engineering/research/sources.json and
docs/lab/engineering/research/source-register.md (read live on 2026-11-30, read-only page fetch). Reused: S556 (Idempotency-Key draft),
S084 (RFC 9110), S554/S555 (process kill). Claims are paraphrased. Nothing was downloaded or committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S557 | Claude API, Streaming messages | Event types; Error events; Input JSON delta | A stream ends with message_stop; error events (e.g. overloaded) can end it early; tool inputs are complete only at content_block_stop. | "Response incomplete" is a distinct, possibly charged outcome, never saved as a result. | Count partial streams as free failures; save partial content. | `core.workspace_inflight_standalone` |
| S556 (reused) | IETF Idempotency-Key draft | 1; 2.6-2.7 | Retrying a non-idempotent request without server support may duplicate it. | Retry only by an explicit, acknowledged person choice, as a new linked attempt. | Automatic retry. | `test_workspace_crash` killAfterSendOffersExplicitRetry |
| S084 (reused) | RFC 9110 | 9.2.2 | Clients should not automatically retry non-idempotent requests. | Restart never resends. | Auto-retry. | `test_workspace_crash` |

## Design summary

Outcomes: never_sent, in_flight, unknown, response_incomplete, committed, failed, cancelled. Pending decisions list the
unresolved never_sent (Send / Abandon), unknown and response_incomplete (Retry / Abandon) requests with a plain
explanation of possible charges. Resolution is person-only and recorded with the actor label; a billable retry needs an
explicit acknowledgement and creates a new intent linked by retry_of in the same transaction; abandon never hides spend
of a request that was dispatched.

## Observed result (this host, 2026-11-30)

Child process killed with TerminateProcess after a stand-in send: the reopened workspace listed the request as unknown
(billable) with Retry/Abandon and the possible-charge explanation; reopening, recovery and listing added no request; a
retry without acknowledgement and a retry by an agent were refused; the acknowledged retry recorded a linked intent and,
when dispatched, added exactly one request; neither the old nor the new attempt could be dispatched again. After a kill
following the intent only, the request was listed as never sent with Send/Abandon; abandoning it counted nothing.

## Limits

Stand-in sender only; no provider was contacted and no real interrupted stream was produced. The UI that shows these
choices (keyboard and screen-reader accessible buttons) belongs to the recovery and composer features; this feature
supplies the model. Process kill only.
