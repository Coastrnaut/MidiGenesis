# Research: MG-277 Mutation catalog

## Existing code inspected

- `src/evolution/evolution.cpp` (MG-089): 6 operators (`phrase, rhythm, chord, octave, arrangement,
  instrumentation`) selected by enum, applied in place, respecting `Track::locked`, `Note::locked`,
  `ChordEvent::locked` but not `Section::locked`; failures are `applied=false` without error codes. Count before
  this feature: **6**. `evolve()` draws `ops[rng.below(6)]`, so changing the enum would change every historical
  evolution result and campaign hash: the round-1 set is frozen and the catalog is a separate API.
- `theory.h`: scales (`findScale`, `degreeOf`, `degreeToPitch`, `snapToScale`), chord qualities
  (`chordQualities`, `makeChord`), substitutions (`substitute`), instrument ranges (`defaultInstrumentFor`).
- `validate.h`: hard errors (ids, pitch, velocity, negative time, zero duration, channel, program); same-pitch
  overlaps are warnings under the default policy.

## Decisions

- **Separate versioned catalog** (`mg.mutations.v1`), string ids `family.name`; round-1 enum untouched
  (fixture preservation, FR-008). Alternative (extending the enum) rejected: changes `evolve()` draws.
- **Transactional application**: operate on a copy, validate, audit locks, then commit; any error leaves the
  input byte-identical. Alternative (in-place with rollback log) rejected as error-prone.
- **Editable-set model** for locks: one predicate shared by all operators (track lock, note lock, chord lock,
  section lock by onset). Section locks are newly honoured by the catalog (not retrofitted to round 1).
- **Allowed pitch range** = union of role default range and current editable span, so pre-existing material
  never blocks an operator and operators never widen beyond the role range.
- **Postconditions as data + test oracles**: each operator declares a `touches` mask (generic invariant:
  everything not declared is identical) and the test file implements an independent formula per operator.
- **Bounds**: additions limited to one per editable note (pedal: one per bar), track cap 20 000 notes.

## Sources

- **S049** Biles 1994, GenJam (register entry, abstract level): musical genetic operators act on musically
  meaningful units (measures, phrases) and include transposition, inversion, retrograde, rotation-like
  operations. Used only as precedent that symbolic musical mutation operators are a known technique.
- **S050** Miranda & Biles (eds.) 2007, Evolutionary Computer Music (register entry, bibliographic level):
  general reference for evolutionary operators on symbolic music. Limitation: only the bibliographic record
  was verified; no specific chapter claim is made.
- Classical motivic transformations (transposition, inversion, retrograde, augmentation, diminution,
  sequence) are standard music-theory vocabulary; no specific text is copied or relied on.

No new external source added; no network access in this run.
