# Research: The album loop's palette, motif and order checks

## R1 Why the percentile is empty

- Finding: the record is filled from `report["sequence"]["percentile"]`. The order report has no such member; it has `chosen.percentile` and
  `current.percentile`. Reading a missing member gives null, so every record so far holds null.
- Decision: read `current.percentile`, the album's own order.
- Alternative: add a top-level member to the order report (would change a published report).
- Readers: the album evidence reader takes a number or null.

## R2 Good plan

- Palette: the programs of the pitched tracks of the four plans, compiled by the test. Motif: six
  notes of one bar (B4 G4 D5 A4 E5 G4), added to every plan as one more part in the first verse.
- Why each song: the verdict compares the number of songs with a use against what chance explains. One song of four can be within chance; four of four is above it
  in the existing motif map test too. The songs must not count as copies of each other because of it: the duplicate check leaves declared motifs out.
- Expected: 6 pair items, 4 palette items, 1 motif item, all true; satisfied; no repair.

## R3 Bad plan

- Songs: the four plans without the added part. Palette: one program that none of the songs uses. Motif: six notes with leaps of 18 and 16 semitones in a long-short rhythm.
- Expected: the 6 pair items true, the other 5 false, none of them held; the outcome is not "satisfied".

## R4 Own reading of the notes

- Decision: the test looks for the motif's steps in consecutive notes of each track (-4, 7, -5, 7, -9 semitones for the good one). It must find them in every song
  of the good plan, and must not find the leaps of the bad motif in any song.
