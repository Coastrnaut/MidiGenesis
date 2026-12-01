# Data model: MG-512 Transport state

Session state only. Nothing is persisted.

| Entity | Fields | Rules |
|---|---|---|
| `TransportOwner` | `None`, `Song`, `InstrumentPreview`, `CandidateAudition` | `ownerName()` gives the stable string ids `none`, `song`, `instrument_preview`, `candidate_audition` |
| `PlayState` | `Stopped`, `Playing`, `Paused` | see the transitions below |
| `TransportSnapshot` | owner, label, contentKey, duration (s), position (s), state, loopStart, loopEnd, stale | `0 <= position <= duration`; the loop is active only when `loopEnd > loopStart` |
| `TransportEvent` | kind (`Claimed`, `Preempted`, `Played`, `Paused`, `Stopped`, `Sought`, `Invalidated`, `Released`, `Ended`), owner, position | appended in order; there is exactly one `Preempted` per replaced owner |

Transitions:

```text
None --claim--> Stopped(owner)
Stopped/Paused --play--> Playing   (refused: no owner, stale)
Playing --pause--> Paused
any --stop--> Stopped (pos 0)
Playing --sync(player ended)--> Paused (pos = duration), Ended
any(owner X) --claim(Y)--> Stopped(Y), Preempted(X) when X != Y
any(owner X) --invalidate(X)--> Stopped, stale
any(owner X) --release(X)--> None
```
