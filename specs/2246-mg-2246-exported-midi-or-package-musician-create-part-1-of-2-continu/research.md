# Research: Chord symbols, no sound changes, and production MIDI from the studio command

## R1 Chord kinds (MusicXML 4.0, types `kind-value` and `degree`, vendored schema in tests/fixtures/musicxml)

- Decision: one fixed table for the 30 chord qualities of the theory library. A quality that MusicXML names gets that name. Others get the nearest name plus a degree
  (for example `7b9` = dominant, add 9 lowered; `7sus4` = suspended-fourth, add 7). An unknown one gets `other`.
- The `text` attribute always carries the song's own suffix, so the reader shows what the musician wrote.

## R2 Position

- Decision: the symbol stands before the note or rest that is sounding at that time, with an `offset` when it starts inside it, as tempo marks already do.

## R3 Root spelling

- Decision: the letter and accidental of the chord's own text when they fit the stored root, else the key's usual spelling.

## R4 Program changes

- Decision: remove them, and bank selects, from the finished song in memory; stems and clips are cut from it, so one place is enough.
