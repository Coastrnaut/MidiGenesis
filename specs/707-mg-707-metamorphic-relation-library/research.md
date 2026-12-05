# Research: Metamorphic relation library (MG-707, R6-136)

## R1 Relation model

- **Decision**: a relation = named transform + optional inverse + footprint + expectation table over component
  classes, with an explicit case outcome (`applied`, `identity`, `inapplicable` with reason).
- **Rationale**: Chen et al. 2018 (doi:10.1145/3143561) define a metamorphic relation as a necessary property over
  source and follow-up input/output pairs; the expectation table is that property per class of output value. Segura
  et al. 2016 (doi:10.1109/TSE.2016.2532875) list inverse/equivalence and permutation patterns as the most reusable
  relation shapes; the round trip through the inverse checks the transform itself before it is trusted as a relation.
- **Alternatives**: free-form per-experiment transforms (rejected: not comparable between experiments); expectations
  per metric (rejected here: metric cards map to component classes; R6-137 and later features apply it per metric).

## R2 Tempo scaling exactness

- **Decision**: round the scaled tempo to whole microseconds per quarter and accept the case only if the inverse factor
  restores every tempo exactly; otherwise `inapplicable` (`tempo_scale.not_invertible`).
- **Rationale**: the SMF stores integer microseconds per quarter; the R6-004 songs use tempos such as 124 qpm
  (483871 us), so exact divisibility by 3 (x0.75, x1.5) would almost never hold. With rounding, x0.5 is exact and x0.75
  is always invertible (|3/4 * round(4m/3) - m| <= 3/8 < 1/2); x1.5 and x2 are invertible when the rounding loses
  nothing. Coverage is printed per factor.
- **Alternatives**: exact-divisibility only (rejected: near-zero coverage); scaling PPQ or ticks (rejected by
  Clarification Q3: tick positions unchanged).

## R3 Enharmonic respelling scope

- **Decision**: MGL document level only (Clarification Q4): pitch names in themes, interval motifs, transform axes,
  patches and registers, and absolute chord symbol roots/basses. KEY and modulation tonics excluded (they select the
  key signature written to SMF, so respelling them would change the file); roman numerals excluded (scale degrees).
- **Rationale**: `mgl::pitchToMidi` (src/mgl/semantic.cpp) maps Cb4 to 59 and B#3 to 60, so the `full` twin set keeps
  the MIDI number when the octave digit is adjusted; `theory::parseChordSymbol` accepts single-accidental roots.
- **Alternatives**: respelling on the Composition (impossible: MIDI numbers only; identity by definition).

## R4 Transposition and `mgl::transposeHarmony`

- **Decision**: the relation acts on the Composition (all pitched notes, chord events, keys); chord symbols are
  re-spelled for the new key with `theory::keyPrefersFlats`, the same rule `mgl::transposeHarmony` uses for MGL
  harmony. `transposeHarmony` itself is not called: it moves only harmony intent, while an MGL-plan transposition
  would also need every pitch name, register and patch moved, which is not in scope.
- **Alternatives**: MGL-level transposition (deferred; R6-137 generates scores directly).

## R5 Time shift with tempo/meter maps

- **Decision**: whole-bar shifts insert or remove bars at the start (bar-0 meter and tick-0 tempo stay; later map
  entries move); sub-beat shifts move only events.
- **Rationale**: keeps bar-relative values invariant for whole bars (Clarification Q2) and keeps the SMF round trip
  exact; removal is applicable only when the removed bars are empty, so the inverse never deletes material.

## R6 Drum channel

- **Decision**: channel 9 (GM channel 10, `kPercussionChannel`) is fixed by every channel permutation; tracks on it
  are never transposed.
