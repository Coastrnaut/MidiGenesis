# Contract: locks in a composer session

## Core functions (`orchestration/session_locks.h`)

- `compileOverSong(plan, options, song)`: compiles the plan. When `song` has locks, it compiles over the song and asks the lock
  rule. Result: a composition; or diagnostics and, when a lock is in the way, `lockReason` (one sentence that names the lock).
- `lockedMusicText(song, maxChars)` (in `lock_check.h`): what is locked, as a list; empty without locks. It never gives the reason of a region lock.
- `lockNote(song)` and `LockNotedProvider`: the lock text, and a step that adds it to the system text of each request; everything else passes through.
- `withLocksOf(song, result)`: `result` with exactly the locks of `song` (exact since MG-4044).
- `onlyLocksDiffer(before, after)`: true when nothing but locks differs, or nothing at all (MG-4044; before it `onlyLocksAdded`).

## Lock text in a request

```text


Locked music (the person keeps it as it is; a change to it is refused): track 'Lead'; section 'Chorus' (bars 9-16); region
rl1, bars 5-8 of 'Bass' (notes); chord Dm in bar 3; 2 single notes of track 'Pad' in bars 1, 4. Propose changes to other
music only.
```

At most 1500 characters. A list that is too long ends with "and N more".

## Start refused

`Not started: <reason>. Nothing was sent. Unlock it, or start from a plan of the open song.`

- The rule refuses: the reason is its text, for example "track 'Lead' is locked (bars 1-4 would change)".
- The compile over the song refuses: the reason is the compiler's message, followed by "Locked in this song: <list>".
- The stored region locks cannot be read: "the region locks of this song cannot be read, so nobody can tell what is protected".

The same text after "Not resumed:" for an interrupted run. No request, no consent question, no change to the song, to a listed
session or to its records.

## Approval with an added lock

Refused: `Not applied: ws.service.locked <text of the rule>`; the change keeps waiting. Taken: as every approval, one version,
one undo step, and the added lock is in the song.
