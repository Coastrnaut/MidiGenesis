# Research: MG-3806

## Locating a copy that is not identical

- **Decision**: compare two lines note by note at one constant transposition. Every run of 4 equal notes is a seed; from a
  seed the passage grows both ways over changed notes, while no more than 2 follow each other and no more than a quarter
  of the passage is changed.
- **Rationale**: a changed note breaks two intervals but leaves the transposition of the other notes, so the passage goes
  on after it. Seeds make the search close to linear.
- **Alternatives considered**: exact interval runs (MG-2633) lose the passage at the first changed note; alignment with
  gaps also finds added notes but costs the product of both lengths for every pair of lines and joins unrelated bits.
  Added and removed notes stay a stated limit.

## All tracks combined

- **Decision**: merge all pitched tracks and take the voice lines of the result; also merge every pair of the first 16
  tracks and take the top line; also each track's own top line.
- **Rationale**: when other tracks play between the notes of a split copy, the merged top line of the whole song holds
  their notes too. The pair of the two tracks does not.
- **Alternatives considered**: point-set matching of all notes at a fixed tempo finds more, but finds chance matches in
  dense music and needs the same tempo.

## The minimum span

- **Decision**: 8 equal notes, 8 beats in the reference, 3 different pitches.
- **Rationale**: 8 beats is the MG-1243 rule. Two more notes than its 6 make up for the changed notes allowed here. The
  pitch count keeps held notes and two-note figures from being hits.
- **Limit**: a common scale of 8 notes over 8 beats is still a hit. MG-3807 measures false hits on planted cases.

## Baseline

- **Decision**: a piano roll on a sixteenth-note grid, one bit per sounding pitch. The shorter roll slides along the
  longer one in steps of a beat and through transpositions of up to 12 semitones; the value is the largest cosine
  similarity (shared cells over the root of the product of both cell counts).
- **Rationale**: a plain and well-known measure of all sounding notes, with no melody model, so it is a fair comparison.
- **Alternatives considered**: chroma vectors lose the octave and look alike for all songs in one key.
