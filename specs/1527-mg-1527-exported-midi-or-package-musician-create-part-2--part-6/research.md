# Research: Chord symbols come back from a MIDI file

## R1 Form of the mark

- Decision: `mg:chord ` and a small JSON object at the chord start
- Rationale: exact, readable and checked by the existing JSON reader
- Alternatives considered: lyric events (karaoke players would show them); plain chord names (bass, Roman numeral and length would be lost)

## R2 Where the code is

- Decision: a module of its own, called by the reader with a few lines
- Rationale: the MIDI reader is being changed by another feature at the same time
- Alternatives considered: everything in the reader
