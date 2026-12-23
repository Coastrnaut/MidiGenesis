# Research: MG-3932

All facts were read in the branch `feat/locks-central`; nothing was run.

## D1: the song is asked first

- **Decision**: check the session, ask the song, record in the session.
- **Rationale**: the song is the side that can refuse for reasons the session cannot know (locks, a full disk, another
  writer). The session's own reasons can all be read beforehand.
- **Alternatives considered**: record first and undo the record after a refusal. `CompositionState` has no way back: its
  history grows, `Coordinator::refresh` has already prepared the other changes on the new state, and the refused change
  has lost its result. Rejected.

## D2: one set of reasons

- **Decision**: `CompositionState::checkApproval(const Approval&) const` returns the error that `approve` would give, and
  `approve` calls the same code. Only `approve` marks an outdated change as stale.
- **Rationale**: a second list of reasons in the studio would drift from the first.

## D3: can the last step still fail?

- **Finding**: `approveRow` returns early while a role run is active, so the state has one user during an approval. With
  D2 done, `approve` cannot fail after the check.
- **Decision**: it is still looked at. If it ever fails, the text says that the change is in the song and that the session
  could not record it; the session then sees the changed song at the next approval as every other change of the song.

## D4: after a refusal

- **Finding**: `Coordinator::refresh` leaves a pending change alone while its base is the current state. `run()` returns
  "awaiting approval" at once while the plan is undecided, before any role or provider is started.
- **Decision**: `afterDecision()` stays the one path after every outcome, as it is for the "song changed" refusal today.

## D5: a failed save

- **Finding**: `StudioDocument::approve` changes the song only with a stored version, so its token is still the one that
  the session was prepared on, and the same row can be approved again.

## D7: which changes a lock refuses

- **Finding**: a session compiles its own plan (`compilePlan`), without the open song. Every prepared result is a whole
  song with the locks of that plan. A lock that only the open song has is missing in all of them, so the song refuses all
  of them, with the text that names the locks they would clear. A lock that the plan's song has is kept by the state,
  which refuses to stage a change of it. "One change refused for a lock, the next accepted" cannot happen today.
- **Decision**: story 2 is tested with what can refuse a single approval, a failed save, and for the lock by comparing
  the other prepared change before and after. That a session ignores the locks of the open song is reported to the lead.

## D6: the reopened session

- **Finding**: `approveRestored` asks the song first already and sets "applied" afterwards. A candidate that touches a lock
  is not stored with the session (the workspace refuses it), so after reopening such a row says that it cannot be
  approved. That is so today and stays so.
