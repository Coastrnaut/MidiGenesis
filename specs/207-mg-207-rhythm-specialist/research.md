# Research: MG-207 Rhythm specialist

## Decision 1: metrical weights

- **Decision**: a five-level sixteenth grid (4 downbeat, 3 middle group, 2 group starts, 1 pulses/half-groups,
  0 other), with beat grouping by meter (threes in compound meters, twos plus a final three in odd eighth meters).
- **Rationale**: Longuet-Higgins and Lee (S019) model metre as a hierarchy of nested pulses. Toussaint (S021) and
  Gómez et al. (S022) use positional weights to measure rhythms. Additive grouping of odd eighth meters is
  general practice. The values are an original, simple instance of that hierarchy.
- **Alternatives**: Lerdahl–Jackendoff metrical dots (not in the register); fixed 4/4 weights (not meter-aware).

## Decision 2: syncopation and accents

- **Decision**: weight-difference syncopation, onset to next stronger silent position, normalized per onset; accent
  alignment as the strong minus weak mean velocity.
- **Rationale**: this is the LHL-style syncopation family surveyed in S022. Syncopation matters for groove (S020).
  It is used descriptively, with no perceptual claim.

## Decision 3: distinctness

- **Decision**: Jaccard distance over (bar, grid position) onset sets, threshold 0.2, compared against the current
  rhythm and every accepted candidate.
- **Rationale**: the measure is meter-independent, exact and cheap. The threshold rejects near-duplicates that
  differ only in a few notes.

## Decision 4: candidates

- **Decision**: registry strategies of category rhythm/groove matching the track role, applied through MGL
  `adjust_track` + `regenerate_phrase` and dry-run on a copy.
- **Rationale**: the state applies exactly the same transaction, so the candidate equals what approval produces.
  Locks are enforced by MGL and by the MG-202 invariant.

## Sources

S019, S020, S021, S022 (register). No groove template, recording or artist pattern is used.
