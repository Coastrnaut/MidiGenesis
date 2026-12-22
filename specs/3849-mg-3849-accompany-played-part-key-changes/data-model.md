# Data model: MG-3849

## AccompanyReport (extended)
| Field | Meaning |
|---|---|
| spans, strongNotes, strongChordTones, strongShare | sums over the key stretches (unchanged for one stretch) |
| firstBarBpm, firstBar, lastBar | unchanged |
| keys (new) | the key stretches used, in bar order: first bar, last bar (0-based, inclusive), key |

## KeyStretch (existing, MG-3828)
First bar, last bar, key. Neighbours have different keys.

## Result Composition
Unchanged shape: the played track, CHORDS, BASS; chords now chosen per stretch; key and key changes copied as before.
