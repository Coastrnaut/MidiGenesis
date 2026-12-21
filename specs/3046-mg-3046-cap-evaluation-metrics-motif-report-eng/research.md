# Research: Motif report returns and distractors (MG-3046)

## R1 Which report
- Decision: the MG-1480 theme search report; it is the only report that names transposed, inverted and re-rhythmed
  returns per track (the MG-680 detector reads the top voice only and has no inversion).

## R2 Distractors (theme C4 E4 G4 F4 D4, quarters)
- same rhythm, other contour: C4 D4 C4 B3 C4 (quarters)
- same contour, other intervals: C4 F4 B4 A4 C4 (up, up, down, down with larger steps)
- retrograde: D4 F4 G4 E4 C4
- shuffled pitches: G4 C4 F4 D4 E4
- near miss: C4 E4 G4 G#4 F#4 (third interval by a semitone, fourth by a tone)
- two-note fragment: C4 E4 then rest
- Rationale: each keeps one property of the theme (rhythm, contour, pitch set, first intervals, opening) and breaks the
  pattern a return keeps.

## R3 Oracle
- Decision: a function over the report: for each expected return, a hit in its track starting at its tick with its
  family and an allowed type; for each distractor, no hit starting in its span. Planted runs reuse the same function.

## Implementation notes
(Filled after the first run.)
