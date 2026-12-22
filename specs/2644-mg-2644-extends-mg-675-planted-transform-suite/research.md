# Research

## R1 Interval

- **Decision**: Wilson score interval at 95% (`xstats::wilson`), for the cases and for the songs.
- **Rationale**: it is usable at 0% and 100%, where the usual interval has no width; it is the product's own function.
- **Alternatives**: Clopper-Pearson (wider, offered already for E04); a bootstrap over songs has no width when all songs agree.

## R2 What is not independent

- **Decision**: the interval over cases treats four sizes of one song as independent and is therefore too narrow; the
  report says so and adds the counts per song, which are independent.
- **Alternatives**: only per-song counts; this hides how many cases were missed.

## R3 False positives

- **Decision**: two kinds of negative: the untouched song at the same place, and the passage of the next song at that place.
- **Rationale**: labels exist only for planted copies, so a finding elsewhere may be real; at the untouched place the
  planted copy surely is not there. Real music may still hold the passage by chance; the wrong passage makes that unlikely.
- **Alternatives**: deleting the planted notes (done by MG-680; an empty place is too easy).

## R4 Judging a finding without the detector

- **Decision**: read the notes of the reported voice line at the reported place and test the reported relation directly:
  onsets, lengths and pitches for exact, transposed, augmented, diminished and reharmonised; the pitch order for re-rhythmed;
  the passage's pitches in order with at most the reported added notes for varied; the reported run for fragmented.
- **Rationale**: it uses the finding's claim and the notes, not the detector's search or its scores.

## R5 Section reorder

- **Decision**: for each section take the tempo and metre in force at its first bar and the changes inside it; write them
  again in the new order, only where the value differs from the one in force. Statements before the second section stay.
- **Rationale**: keys are written in the section's own harmony, which starts again with each section, so they already move.
- **Alternatives**: a second relation beside the old one; then the wrong one would still be used.
