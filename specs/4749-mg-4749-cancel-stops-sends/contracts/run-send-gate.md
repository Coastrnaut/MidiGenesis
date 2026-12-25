# Contract: run send gate

`mg::orch::RunSendGate` (thread-safe; the run's thread asks, the window's thread decides).

- `admit()`: returns ok when the run may do something new. Waits while the run is paused, in memory or in the store. Returns an error once
  the run is stopped. Every call reads the stored status again.
- `beginSend()`: `admit()` and one request under way, as one step. `endSend()` ends it. `sendAgain()`: before a repeat, both in turn.
- `pause()`, `resume()`, `stop()`: the person. `stop()` is final.
- Told on the run's thread: a change (the run began or ended waiting, a request ended while paused), and once that the stored status
  ended the run.

Codes: `orch.run.stopped` (stopped by the person), `orch.cancel.cancelled`, `orch.session.closed`, `orch.session.interrupted`,
`orch.session.not_found`, and the store's own codes. Waiting: `orch.pause.pending`, `orch.pause.paused`.

A refused request ends as `Cancelled` / `budget.cancelled`: nothing was sent.

`storedRunStatus(store, session)` is the read behind it (see data-model.md).

The questions, each a function that may wait and answers yes or no. No ends the work unsent:

- `ai::StructuredRequest::mayStillSend`: before the budget layer sends after a wait (a repeat after a rate limit, the pace). Never
  serialised or hashed.
- `ai::ToolLoopOptions::mayTakeTurn`: before a turn that is not replayed, before the journal records it as sent.
- `orch::SessionConfig::mayGoOn`: before each role (not before the review, which sends nothing).

Composer session service: `pause()`, `resumePaused()`, `isPaused()`, `requestInFlight()`, `runGoing()`, `runSession()`, `runName()`.

Order in Run controls: the service first, the store second. A failed store never lets the run go on.
