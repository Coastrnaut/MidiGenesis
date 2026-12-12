# Research: absolute shared-run rule

## R1 Exact step
- Decision: step i = (pitch_i - pitch_(i-1), onset_i - onset_(i-1), length_(i-1), length_i) on a 480-per-quarter grid.
- Rationale: two lines share a run of k notes exactly when k-1 consecutive steps are equal; transposition and time
  shift drop out, rhythm and lengths must match ("exact quote").
- Alternatives: the MG-085 symbols (clamped interval, ratio class) rejected for the rule: they are near-literal, not
  exact, and would let rhythm variants count as quotes.

## R2 Longest run
- Decision: longest common substring of the two step sequences by dynamic programming (two rows), ties resolved by the
  earliest song position, then the earliest reference position.
- Rationale: exact, simple, deterministic; sizes are bounded by the song.

## R3 Minimums
- Decision: 6 notes and 8 beats (two 4/4 bars), both required.
- Rationale: the AC-1 quote (two bars) reaches both; a one-beat overlap reaches neither; reported so readers can re-judge.
