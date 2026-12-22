# Research: MG-2674

## R1 Synthetic song instead of a frozen fixture song
- Decision: build the compositions in the test (one "plant" track, one "drone" track) rather than plant into main-01.
- Rationale: the "no extra whole use" rule needs a track holding only planted notes; a fixture song's own lines could
  produce incidental uses; synthetic inputs also satisfy the no-copied-music rule.

## R2 Expected count oracle
- Decision: expected count = sum of `chanceRate` over cells with a chance rate; band upper = `poissonBinomialUpper` of
  those rates at the band level (0.95). The second call reuses the product's band function on purpose: the band rule
  itself is independently checked by MG-703's `core.r6_album_motif_chance` on hand-built rates.
- Alternatives: re-implementing the Poisson-binomial in the test (duplicate of an already-oracled function).

## R3 Classification rule
- Decision: exact = prime form, 0 semitones, type exact or reharmonised (MG-703's own expectation for an unchanged plant
  in a harmonised song); transposed = type transposed and semitones != 0. Synthetic songs have no chords, so the exact
  plant is expected to be type exact; reharmonised is accepted as in MG-703.

## R4 Repeat artifact
- Decision: rebuild the compositions from scratch (fresh objects) and compare `albumMotifMapJson(...).dump(2)`.
