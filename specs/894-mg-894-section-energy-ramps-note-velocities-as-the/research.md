# Research: MG-894 section ENERGY velocity factor

## R1 Root cause (investigation 2026-12-06, hand-built plan only)

- Decision: the defect is in the MGL compiler, not in the engines.
- Evidence: src/mgl/compiler.cpp passes a constant section ENERGY only to engines that declare an `energy` parameter and,
  for drum engines, sets `energy_velocity = 0` (MG-653 threshold-only response for pinned plans); the MG-637 ramp
  (`applyEnergyRamp`) runs only when `ENERGY a TO b` has a != b and is relative to a. On a hand-built one-section plan
  (contour_arch lead, bass_octave bass, drums_rock kit) the compiled MIDI is byte-identical for ENERGY 0.0..0.5 and
  lead/bass mean velocity is identical at every energy (lead 83.64, bass 90.00); the kit changes only at 0.6 and 0.7.
- Alternatives considered: changing every engine to read energy (rejected: touches dozens of engines and their pins,
  and the grammar describes a section-level velocity ramp, not an engine parameter).

## R2 Curve

- Decision: g(e) = 0.6 + 0.4 e, factor g(e) / g(0.5) (0.75..1.25), neutral at 0.5.
- Rationale: the MG-637 ramp already uses g; dividing by g(0.5) instead of g(a) makes the absolute energy audible
  while keeping every ramp that starts at 0.5 byte-identical (same expression). 0.5 is the energy the arrangement gives
  a section without ENERGY and the neutral TENSION value, so "no ENERGY" and "ENERGY 0.5" agree.
- Alternatives: the legacy song engine's 0.75 + 0.35 e (rejected: not neutral at any declared value used in MGL plans
  and would change every plan with ENERGY 0.5); a steeper curve (rejected: more clamping at 127).

## R3 Drums

- Decision: keep the threshold-only pattern response for section ENERGY (MG-653) and add the velocity factor.
- Rationale: the pattern stays as pinned; the loudness now follows energy continuously, which removes the dead zone and
  outweighs a threshold that adds soft hits on the hand-built fixture (checked by the test).

## R4 Hash changes

- Decision: let the full Release suite find every changed pin or golden; update determinism pins by a new version
  entry and other goldens by regeneration, listing each in implementation-notes.md with the note
  "MG-894: section ENERGY velocity factor".
- R6-004 songs: neither read, rendered nor measured by this feature's spec, fixtures or tests. If an existing test pinned
  on them fails, only the pinned value is updated (the test's own output), listed, and reported to the lead.

## R5 Export route

- Decision: `midigenesis_ws studio export --input PLAN --format mid --out DIR --json` (documented headless route), read
  back with the core MIDI reader in the check program's `smf` mode.
