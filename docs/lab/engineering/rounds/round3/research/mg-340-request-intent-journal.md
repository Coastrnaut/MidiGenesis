# MG-340 Request intent journal: research notes

Round 3 research note (one file per feature). New source S556 is registered in docs/lab/engineering/research/sources.json and
docs/lab/engineering/research/source-register.md (read live on 2026-11-30, read-only page fetch). Reused: S084 (RFC 9110 method
properties), S071/S400 (Anthropic API errors), S553 (crash testing), S554/S555 (TerminateProcess, QProcess), S459.
Claims are paraphrased. Nothing was downloaded or committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S556 | IETF draft Idempotency-Key header (-09) | 1; 2.1-2.2; 2.4; 2.6-2.7 | POST is not idempotent; after a timeout the client cannot tell whether a retry is safe; servers that implement the draft recognise retries by key. | Without assuming server-side deduplication, the client records "never sent" vs "possibly sent" durably and never re-dispatches. | Provider idempotency keys (not assumed); automatic retry (duplicate charges). | `core.workspace_intent_standalone`, `test_workspace_crash` |
| S084 (reused) | RFC 9110 | 9.2.2 Idempotent Methods | Clients should not automatically retry non-idempotent requests. | No automatic resend on restart. | Auto-retry. | `test_workspace_crash` |

## Design summary

- Migration 0005 adds `request_journal` (one row per attempt: billable, request digest, retry-of, dispatch time,
  response state and resolution for MG-341). Pinned by SHA-256; independent of the provider-budget migrations
  0002-0004 (another branch); applied and verified by version.
- `recordIntent` commits attempt (intent + reservation), journal row and event before anything can be sent;
  `beginDispatch` commits the intent -> dispatched mark; a `DispatchPermit` exists only after that commit, and
  `dispatch` calls the sender only with it. Budgets are recomputed from durable rows; persistence failures (MG-337
  tracker) pause new intents.

## Observed result (this host, 2026-11-30)

Child process killed with TerminateProcess at three points (after the intent commit, after the dispatch mark, after a
stand-in send that appended to a request log): reopening and recovery added 0 requests in every case; the never-sent
intent could be sent exactly once on request; the dispatched attempts became uncertain and every re-dispatch was
refused; budget usage after reopening equalled the value the child reported before the kill.

## Limits

Stand-in sender only (local file); no provider was contacted. Exactly-once delivery is not claimed. Process kill only;
no power-cut claim. The provider factory is not yet wired to require a `DispatchPermit` (provider routing and
orchestration features); this feature supplies the journal and the permit type.
