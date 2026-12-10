# Research: MG-1108

## R1 Where the raised third enters
- **Decision**: in `generateAmbience` (`ambient_texture`), swell intervals {0, 7, 16}.
- **Evidence**: per-track pitch-class shares of the A2 SMF for P001 seed 2026 on this branch: PAD F# 16.4% (onsets
  every four bars), PIANO/LEAD/BASS no F#. The MGL document from the plan has no HARMONY (the plan has no section
  harmony), so `ctx.chords` is empty and the swell root is the key tonic D; D + 16 = F#.
- **Alternatives**: (a) MGL migration losing the mode: rejected, `KEY` keeps `minor` (legacyToMgl1 copies scale to
  mode); (b) refinement: rejected by MG-889 (A1 and A2 differ by under 0.5 points on F#).

## R2 Fix location
- **Decision**: engine rule (chord third, else scale third, else none).
- **Rationale**: the engine is wrong for any minor chord or minor key, not only for P001; the conversion is correct.
- **Alternatives**: add a default harmony in planToJson/migrateJson: changes every plan-to-MGL score and hides the
  engine fault; drop the swell third entirely: changes all major output.

## R3 Byte-identity
- **Decision**: major-third-first lookup in chord and scale; for major chords and major keys the interval stays 16.
- **Rationale**: FR-002; RNG draws (`rng.chance`, `rng.range`) are taken in the same order because the choice draws
  nothing.

## R4 Notes-only estimate
- **Decision**: measure after the fix; if it still reads D major, report under FB-029 (Clarifications).
- **Rationale**: the estimator is a separate finding; the threshold is FB-028's own.
