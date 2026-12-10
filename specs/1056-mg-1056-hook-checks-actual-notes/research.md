# Research: MG-1056

## R1 Engines
- **Decision**: slot engines fixed by the clarification; run through `GeneratorRegistry::builtin().run(id, input,
  RandomStream(seed))` with role Lead, `startBar`, `bars`, `low/high` = declared range, params default except
  `chord_snap` = 0 where declared.
- **Rationale**: existing strategies (POP-01: "using existing melody/motif strategies"); registry validates params.

## R2 Seeds
- **Decision**: seed(slot, attempt) = request seed + 1000 x slot + attempt; the registry's substream by id keeps
  slots independent.

## R3 Strong beats and chords
- **Decision**: `isStrongBeat(ctx, note.start)` and `ctx.chordAt(note.start)`; chord tone = pitch class in the chord's
  `pitchClasses`; no chord at a strong-beat onset → that onset is `not_estimable` and excluded from the ratio; no chord
  at all → finding status not_estimable.

## R4 Measures
- phrase: bars and beats between first onset and last end; rhythm: onset count and distinct durations; contour: span
  (max - min pitch) and direction changes of the successive nonzero intervals; repetition: cells = consecutive pairs of
  successive intervals, share = cells equal to an earlier cell / all cells (0 with fewer than 2 cells).

## R5 Identity
- **Decision**: normalised form = sorted by (start, pitch) list of (start - hook start, duration, pitch - first pitch);
  equal normalised forms are identical (covers transposition).
