# Contract: run send gate

`mg::orch::RunSendGate` (thread-safe; the run's thread asks, the window's thread decides).

- `admit()`: returns ok when the run may do something new. Waits while the run is paused, in memory or in the store. Returns an error once
  the run is stopped. Every call reads the stored status again.
- `beginSend(wait)`: `admit()` and one request under way, as one step. `endSend()` ends it. Without `wait` a paused run is an error at once.
- `GatedRequest`: one request of the run, from the first yes to its answer. It answers the layers that wait inside the provider chain.
- `pause()`, `resume()`, `stop()`: the person. `stop()` is final.
- Told on the run's thread: a change (the run began or ended waiting, a request ended while paused), and once that the stored status
  ended the run.

Codes: `orch.run.stopped` (stopped by the person), `orch.cancel.cancelled`, `orch.session.closed`, `orch.session.interrupted`,
`orch.session.not_found`, and the store's own codes. Waiting: `orch.pause.pending`, `orch.pause.paused`.

A refused request ends as `Cancelled` / `budget.cancelled`: nothing was sent.

`storedRunStatus(store, session)` is the read behind it (see data-model.md).

The questions, each a function that may wait and answers yes or no. No ends the work unsent:

- `ai::StructuredRequest::askToSend(what)`: for a layer that waits before it sends. `Waits`: the request waits for its turn and is not
  under way. `Now`: the turn has come; yes, wait (give the turn back), or no. `WhenAllowed`: wait until the run may go on; yes or no.
  Asked by the studio's shared AI connection and by the budget layer. Never serialised or hashed.
- `ai::ToolLoopOptions::mayTakeTurn`: before a turn that is not replayed, before the journal records it as sent.
- `orch::SessionConfig::mayGoOn`: before each role (not before the review, which sends nothing).

Composer session service: `pause()`, `resumePaused()`, `isPaused()`, `requestInFlight()`, `runGoing()`, `runSession()`, `runName()`, `resumeRefusal()`, `endsBeforeClose()`, `endForClose()`.
Its status reader is the one place for conditions of the run: first the stored status, then the song, folder and branch shown. The
window's thread notes its answer with the number of the document's change (`StudioDocument::shownMark()`). The run reads the note; when the
numbers differ or a change is under way, it asks in the window's thread and waits for the answer. A further condition (MG-4707) goes there. Code: `composer.other_song`.

Document: `shownSong()` numbers the songs of this session by content; an edit keeps the number. `saveDraftOn(branch, key, text)` stores a
draft on a branch that need not be shown.

`orch::sendRecorded`: one request without tools through the run's durable loop runner. An answered request is not sent again; its recorded
answer is returned.

`holdSends()`: the first half of `pause()`; requests are held, and no text appears yet.

Order in Run controls: the service holds the requests, the store keeps the pause in a transaction of its own, then the text says it. A failed
store never lets the run go on.

## A stored place for each paid answer (FR-022)

- `ai::mayCharge(provider)`: a real model that is not on this computer or that uses the person's account.
- `ai::StructuredRequest::recorded`: set by the durable tool loop once the song holds the record of the loop. Never serialised or hashed.
- `orch::ensureRoleTasks`, `orch::answerSession`: make the places before the run starts (see data-model.md).
- Refusal `orch.run.no_place` (`PolicyRefused`, nothing was sent): from the loop runner when the role has no task, and from the run's gate for
  every paid request that is not marked as recorded. A free model may answer in memory.
- `orch::SessionConfig::recorder`: records single requests also when the tools are off.

`DurableRoleLoopConfig::onNotRecorded(role, reply)`: told when a record could not be stored; `reply` is true for the reply to a request that was
sent (`DurableLoopRun::replyNotRecorded`), so the answer for `role` is lost. The run's gate then refuses with `composer.not_recorded`, and the end of the run says which.

## Changed locks (FR-023)

`ResumeInfo::lockChange` holds the whole text when only locks differ; `available` is false then. Resume shows it and sends nothing.

## The last question (FR-024)

- `ai::StructuredRequest::lastCheck`: a `Status`, asked on the sending thread. `ai::refusedAtLast(req)` turns an error into a refusal of kind
  `PolicyRefused` with the same code and message. Asked by the run's gate, the shared AI connection and the budget layer, each before it
  passes the request on, and last by the `private_check` layer next to the connection. Never serialised or hashed.
- `gui::inWindowThread(closing, f, closed)`: how such a question reads the window's song. After `closing` is set, `f` never runs.
