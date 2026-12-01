# Contract: fault-injection crash harness (MG-558, reused by MG-559..MG-562)

## Child (`fault_dispatch_child <song-folder> <point>`)

- Creates the song folder: `workspace.sqlite` (real SQLite store), the seeded song (Bass track with notes, a locked Pad
  track, one locked Bass note), a plain guided session with one bass task (profile `pp_c1a0de00c1a0de00`), a provider
  budget `crash-song` and a consent ini; grants session consent for the Claude-like destination.
- Builds the Claude-like chain through `ProviderFactory` with the logging scripted adapter (`transport.log`).
- Runs: reserve + journal intent (`recordLinkedIntent`) -> journal `dispatch` -> permit consumed -> chain `send`.
- Points: `after-intent` (READY after the intent returned), `after-dispatch-mark` (READY inside the sender callback,
  permit not consumed), `in-pipeline-before-transport` (the adapter prints ACK and terminates the process before writing
  its attempt line). Unknown point: exit 2. Errors: exit 1 with one stderr line.
- Never writes anything after its READY/ACK line.

## Oracle (`fault_oracle.h`, Qt-free)

- `crashFingerprint(store, session, label)` -> Json (data-model.md).
- `canonicalViolations(acknowledged, reopened)` -> list: persistence, versions, locks, locked notes differ.
- `budgetViolations(acknowledged, reopened)` -> list: accounted figure differs (refund or extra charge).
- `transportViolations(before, after)` -> list: attempts added.

## Parent (`fault_harness.h`)

- `runToReady(exe, args)`: start, read until `READY`, kill, return parsed JSON. `runToSelfKill(exe, args)`: start, wait
  for exit, require exit code 9, return the last `ACK` JSON.
- `reopenInStudio(folder)`: `StudioDocument::attachWorkspace(folder)` with no decider (default Recover), returns the
  scan summary; transport counters before/after.
- `transportAttempts(folder)`: line count of `transport.log`.
