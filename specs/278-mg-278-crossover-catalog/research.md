# Research: MG-278 Crossover catalog

## Existing code inspected

- `crossover()` (MG-090, `src/evolution/evolution.cpp`): section-wise choice from A or B, requires identical
  section boundaries, track count and track role order and equal first-bar meter; clips at section ends,
  re-assigns every id (A identities lost), ignores locks, logs text only. Used by `evolve()`; unchanged here.
- MG-277 `inLockedSection`, editable-material model; `theory::snapToScale`, `defaultInstrumentFor`.

## Decisions

- **Child based on A** (A identities kept, A locks honoured). Alternative (symmetric child with fresh ids)
  rejected: loses provenance and lock semantics.
- **Shortest tonic transposition** (-6..+5) aligns keys without large register jumps; modes not reconciled
  (recorded as a repair note when the scale names differ).
- **Role pairing in order**, tolerant of different track orders and counts; unpaired tracks keep A material.
- **Section mapping by label, then index; tiling** for length differences: deterministic and explainable.
- **Repair before validation**: clip, octave fold, overlap shortening, velocity clamp; flags on origins.
- **Phrase rule**: rest of at least one beat (ppq), same family of rule as MG-266 phrase splitting, but
  implemented locally on one track.

## Sources

- **S049** Biles 1994, GenJam (register, abstract level): crossover on measure and phrase units of solos.
  Precedent only for unit-level musical crossover.
- **S050** Miranda & Biles (eds.) 2007, Evolutionary Computer Music (register, bibliographic level): general
  reference for evolutionary recombination of symbolic music. No chapter-specific claim.

No new source added (offline run).
