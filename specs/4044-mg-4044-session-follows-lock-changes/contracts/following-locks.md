# Contract: a session follows the locks of the open song

Extends [session-locks.md](../../3947-mg-3947-composer-session-song-locks/contracts/session-locks.md).

## Core

- `SessionConfig::openSong`: gives the open song, or nothing when there is none to follow. Called on the run's thread before each role, before the
  parallel analysis roles and before the review. Empty: nothing is taken over.
- `CompositionState::takeLocks(song)`: the current version with exactly the locks of `song`. Error `orch.state.empty_change` when they are the same
  already, `orch.state.limit` when the history is full.
- `withLocksOf(song, result)`: `result` with exactly the locks of `song`; a lock without a counterpart in `result` is missing there.
- `onlyLocksDiffer(before, after)`: true when nothing but locks differs, or nothing at all.

## Record

- `locked from here on: track 'Lead'; section 'Chorus' (bars 9-16)`
- `locked from here on: the whole song (its region locks cannot be read)`
- `nothing is locked any more`

## Proposals from before the lock

Decision `invalid`; the reason begins with `invalid:` and names the lock. A change that leaves every note alone but would let locked bars sound
differently is found when it is staged: decision `kept`, state `not_staged`, the reason names the lock. Neither is offered for approval.

## Approval

| Open song against the version of the session | Result |
|---|---|
| equal, or only locks differ | put to the song with exactly its locks |
| anything else differs | `ws.service.stale`, as before |
