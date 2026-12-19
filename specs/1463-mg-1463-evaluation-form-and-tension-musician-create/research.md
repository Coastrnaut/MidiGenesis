# Research: MG-1463

## R1 Where the lift is applied
- Decision: after groove, humanization and channel assignment (so the drum channel is known), before id allocation.
- Rationale: the lift then changes pitch only, so the unlifted and lifted songs have the same timing, velocities and
  random draws, which makes the acceptance test an exact comparison.
- Alternatives: generating the final chorus in a lifted key (changes engine draws and theme recurrence; the comparison
  would no longer be exact); a template field (no catalog template would set it, so it is dead data).

## R2 Chord rewrite
- Decision: rebuild each chord from its roman numeral in the lifted key (`romanToChord(roman, liftedKey)`), keeping start,
  duration and flags; symbol spelt with the lifted key's preference.
- Rationale: root, tones and symbol stay consistent with the chord grammar. A chord without a roman numeral (none in
  generated songs) is transposed numerically and its symbol left as is.

## R3 Out-of-range notes
- Decision: move by octaves into 0..127 (same rule as the declared-range step in composeSong).

## R4 Key change record
- Decision: one `KeyChange{bar = finalChorus.startBar, key = {(tonic + lift) mod 12, scale}}` appended to
  `Composition::keyChanges` (empty in generated songs before this).
