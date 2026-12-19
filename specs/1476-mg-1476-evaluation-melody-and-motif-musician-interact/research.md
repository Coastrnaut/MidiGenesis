# Research: lyric setting onto a melody

## R1 Optimal grouping
- Decision: dynamic programme over (syllable i, start onset j): best[i][j] = best score with syllables 0..i-1 placed and
  syllable i starting at onset j; transition by a running prefix maximum, so O(S × N). Score is lexicographic
  (stressedOnStrong, unstressedOffStrong, earlier-shorter) packed into one integer with weights that keep the order strict.
- Rationale: exact optimum (the 80% bar is met whenever any grouping meets it) and small.
- Alternatives: greedy left-to-right (can miss a later strong beat); one note per syllable (the fail case).

## R2 Tie-break "earlier syllables shorter"
- Decision: among equal (1)/(2) scores, prefer the lexicographically smallest vector of start onsets (each syllable as early
  as possible), realised by taking the smallest j on ties during back-tracking.
- Rationale: deterministic, puts melismas toward the end.

## R3 Strong beat
- Decision: reuse `lyricStrongSlot(num, den, slot)` on the eighth grid (ppq/2); an onset off that grid is not strong.
