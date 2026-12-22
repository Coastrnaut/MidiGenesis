# Research: MG-3107

## Independent length
- Decision: length = latest note end of the song's composition, converted with the exact microsecond conversion of its own time map (tickToMicros), rounded half up to the millisecond.
- Rationale: a different conversion path from the cue sheet's floating-point seconds, so an error in either shows; both round to the millisecond.
- Alternatives: calling album::songLengthMs (same code as the product: not independent); reading length_seconds from the sheet (circular).

## Planted runs
- Decision: edit copies of the real album.cues.json (one start +1 ms; rows 1 and 2 swapped) and drop one transition from the observed set.
- Rationale: proves the validator, not a hand-made fixture, rejects realistic faults.

## Audio
- Decision: `--wav` through the existing offline renderer into the scratch folder; the validator checks a RIFF/WAVE header and a non-empty data size.
- Alternatives: REAPER (excluded by the brief).
