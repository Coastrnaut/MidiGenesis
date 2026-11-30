# Research: MG-189 Melody tools

## D1 Confinement as a separate, reported step
- **Decision**: after every generator call apply: drop notes starting outside [t0, t1); shorten notes ending after t1; fold
  pitches outside [low, high] by octaves when `high - low >= 11` (an octave of pitch classes fits), else drop; sort by start then
  pitch; report counts.
- **Rationale**: the generators are reused unchanged and some can emit material past their nominal span or register; the tool
  contract ("exact spans, pitch range") is enforced in one place and the adjustments stay visible (no silent clamping).
- **Alternatives**: refusing any out-of-span output (rejected: makes useful tools fail for a single long final note); clamping
  pitch (rejected: changes pitch classes).

## D2 Seeds
- **Decision**: one `RandomStream(seed)` per call, passed to the generator; motif-based tools draw the motif first from the same
  stream (documented order), so results depend only on the request.

## D3 Motif as MGL theme material
- **Decision**: `melody.motif` also returns `pitch_names` (scientific pitch names, C4 = 60, spelled by the key) and `rhythm`
  (reduced fractions of a whole note, e.g. `1/8`), which `melody.apply_motif` accepts (`replace_motif` motif + rhythm).

## D4 Counterpoint layout
- **Decision**: one cantus note per bar starting at `start_bar`; both voices returned as notes of one bar each; the checker's
  violations reported.

## D5 Apply path
- **Decision**: `melody.apply_motif` builds `Transaction{base_revision, [replace_motif{theme, motif, rhythm}]}`; tracks playing
  the theme are re-tiled by the engine, which refuses locked tracks/sections; candidate stored in session memory.
