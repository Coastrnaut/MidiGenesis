# Data Model: Note release velocity is kept

## Note

| Field | Meaning | Rules |
|---|---|---|
| releaseVelocity | how fast the note ends, from its note-off | 0 = none (written as 64); else 1..127; validation refuses values outside 0..127 |

Stored form of a note: `[id, start, duration, pitch, velocity, articulation, locked, motif]`, plus `releaseVelocity` as a ninth value only when it is not 0.

## Reading options

| Option | Default | Set by |
|---|---|---|
| keep release velocity | off | the studio's MIDI import; `midigenesis_ws import` |

When on, a note-off with a value other than 0 and 64 gives its note that value and is not counted as lost.
