# Research: locating shared passages

## R1 What locates a passage
- Decision: the MG-1243 longest exact run (first note index in both lines, note count).
- Rationale: one contiguous span in each song; exact, so the span is the copied notes and nothing else.
- Alternatives: n-gram positions rejected: the MG-085 fingerprint is a set of hashes without positions, and near-literal
  n-grams can be scattered, giving no single span.

## R2 Bars
- Decision: `bars` = [bar of the first onset + 1, bar of the last sounding tick (end - 1) + 1] from each song's own
  meter map; a reference known only as lines uses a 480-per-quarter 4/4 map.
- Rationale: bars match what a reader sees in the song; the end rule keeps a passage that ends on a bar line in its bar.

## R3 Attribution per source
- Decision: each match row keeps the run found for its own (source, line, track) key; no span is shared between rows.
- Rationale: AC-2's failure mode (span of the first source copied to the second) cannot arise when spans are looked
  up by the row's own key; the swapped-label control proves spans follow the notes.
