# Research: MG-4044

Read in the code of this branch on 2026-12-22.

## D1: Where the locks of a session come from

- **Finding**: the compiler never sets a lock (`src/mgl/compiler.cpp` writes `locked = false` for each note it makes; locked parts come from the base
  song only), and a role may not lock (`orch.state.not_permitted`). So every lock in a session's copy came from the open song.
- **Decision**: `withLocksOf(song, result)` becomes exact: what is locked in `song` is locked in its counterpart, everything else is unlocked, the region
  locks are those of `song` or none. The rule for counterparts stays that of MG-3947.
- **Alternatives**: remember which locks were added since when, and take back only those: three songs to compare instead of two, and wrong after a lock
  that came and went during one role.

## D2: How a running session sees the open song

- **Finding**: the run has its own thread; `StudioDocument` belongs to the window's thread.
- **Decision**: `SessionConfig::openSong`, a function that gives a shared copy of the song or nothing. The studio keeps such a copy behind a mutex and
  renews it on `StudioDocument::changed`, which also comes for an edit that a song folder has not stored yet. Copies are made only while a session
  runs and once when it starts or goes on.
- **Alternatives**: ask the window's thread and wait: a closing window waits for the run, so both could wait for each other. Read the song folder: misses
  the edits that wait there, and classic songs have none.

## D3: A lock in the copy is a new version of the copy

- **Finding**: every proposal names the version it was made on (`baseSequence`, `baseRevision`), and the identity of a version covers locks.
- **Decision**: `CompositionState::takeLocks(song)` makes a new version by the person with kind `lock_update`. The coordinator moves its queued proposals
  to it, as `refresh()` does after an approval; the review dry-runs each on the new version, and there the lock rule refuses with the lock named.
- **Finding**: changes that are staged for approval exist only before the first role (the plan) and after the last. Neither is a moment at which locks are
  taken over, so no staged change loses its base.
- **Finding**: the revision role works from the critique by place, not by version, so a critique from before the lock stays usable.

## D4: What counts as out of date

- **Decision**: `onlyLocksDiffer(before, after)`: the two songs are the same once their locks are left out; true also when they are equal. It replaces
  `onlyLocksAdded`. An edit that was taken back therefore does not cost the session.

## D5: The record

- **Decision**: one entry `locks` by the coordinator, "locked from here on: <list>" or "nothing is locked any more", when the list differs from the one
  written last. At the start without locks nothing is written, so records of such sessions do not change. The list is `lockedMusicText` with at most
  240 characters, because an entry holds 300.
