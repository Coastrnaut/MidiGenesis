# Research: MG-5402

By reading integ/g38 (1710715a7c) on 2026-12-31. Nothing was timed on its own.

## Where a close waits

- Decision: change the wait at the start of a write transaction only.
- Rationale: the song's file uses write-ahead logging. Readers don't wait for a writer, and a transaction that has the lock doesn't wait again. The only wait is `BEGIN IMMEDIATE`, up to `busyTimeoutMs` (5 s).
- Alternative: a check "is it busy?" before the steps. Rejected: the answer can be out of date one moment later, and a step would be left out.

## How the waiting time is set

- Decision: `PRAGMA busy_timeout` directly before `BEGIN IMMEDIATE`, and the usual value again directly after it.
- Rationale: the connect options set the same value when the file is opened; the pragma changes it for one open connection.
- Alternative: a second connection with a short timeout. Rejected: opening it also takes locks, and one song would have two writers in one window.

## What counts as waiting

- Decision: the time from the start to the end of the attempt to take the lock, by a steady clock, and the time the close waits for a save that was on its way.
- Rationale: slow work (a large song) must not use up the wait of the next write.
- Limit: the engine adds up the pauses it asked for. Where a pause lasts longer than asked for, the real wait is longer than the 5 s it was allowed. The object counts at most what the wait was allowed, so later writes keep their time and the close can last longer by the overruns.

## How a question is noticed

- Decision: the main window's own event `WindowUnblocked`, and the explicit renewal at "Retry save".
- Alternative: a call at each message box (nine places in five classes). Rejected: the next new question would forget it.

## Sessions with nothing to record

- `SessionService::recoverAfterRestart` takes the write lock before it looks whether a step is running. With nothing to move it rolls back. A held song therefore makes the close "not normal" because of a session that needed nothing.
- Decision: look first with `load()`; it is the same rule that the read-only branch uses.

## Consequence that a person can notice

- A hold that ends between 5 s and today's longer total leads to one question more. "Retry save" then stores everything.
