# Contract: run send gate

`mg::orch::RunSendGate` (thread-safe; the run's thread asks, the window's thread decides).

- `admit()`: returns ok when the run may do something new. Waits while the run is paused, in memory or in the store. Returns an error once
  the run is stopped. Every call reads the stored status again.
- `beginSend()`: `admit()` and one request in flight, as one step. `endSend()` ends it.
- `pause()`, `resume()`, `stop()`: `stop()` returns true for the call that stopped the run.
- `onHold(bool)`: told when the run starts and ends waiting. `onRefused(Error)`: told once when the stored status ended the run.

Codes: `orch.run.stopped` (stopped by the person), `orch.cancel.cancelled`, `orch.session.closed`, `orch.session.interrupted`,
`orch.session.not_found`, and the store's own codes. Waiting: `orch.pause.pending`, `orch.pause.paused`.

A refused request ends as `Cancelled` / `budget.cancelled`: "nothing was sent".

`storedRunStatus(store, session)` is the read behind it (see data-model.md).

`ai::StructuredRequest::beforeRepeat`: asked before the budget layer sends the same request again after a rate limit. A returned failure
ends the request. Never serialised or hashed.

`ai::ToolLoopOptions::beforeTurn`: asked before a turn that is not replayed, before the journal records it as sent.

`orch::SessionConfig::beforeStep`: asked before each role. False ends the run as cancelled.

Composer session service: `pause()`, `resumePaused()`, `isPaused()`, `requestInFlight()`, `runGoing()`, `runSession()`, `runName()`.

Order in Run controls: the service first, the store second. A failed store never lets the run go on.
