# Data model: loop audition

## Loop pass

| Field | Meaning |
|---|---|
| `number` | 1-based |
| `start`, `end` | ticks on the song's timeline, half open |
| `startSeconds`, `endSeconds` | the same in seconds, from the tempo map |

Rule: pass 1 starts at the lead-in start, every other pass at the region start; all end at the lead-out end.

## Transposed audition

A copy of the song. A note changes only when it starts in [region start, region end) and its track is not percussion; only its
pitch changes. Ids, order, times, velocities and all other tracks stay equal.
