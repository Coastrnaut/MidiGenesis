# Research: Plan directive realization (MG-637)

Sources: docs/lab/engineering-plan.md EP-16; src/mgl/coverage.cpp (realization status); src/mgl/compiler.cpp
`reportUnrealized`; MG-620 theme_follow (shared compile/preview/lint precedent). No new external sources.

## D1 ENERGY TO carrier
- Decision: velocity gain `g(e) = 0.6 + 0.4 e`, note velocity x g(e(t)) / g(e0), e linear in the note start tick over the section.
- Rationale: engines already receive the start energy as a parameter and run once per section; velocity is the only
  per-note intensity carrier in the score; relative gain keeps the section start byte-identical.
- Alternatives: split the section and run engines per bar with interpolated energy (changes notes and seeds of every
  ramped section, harder to reason about); density ramp (interacts with DENSITY thinning).

## D2 VARIATION
- Decision: move round(0.5 v n) pitched engine notes (seeded selection) to the nearest other chord tone (scale tone if
  no chord) within 7 semitones and the register, skipping same-tick duplicates; drums: velocity +-round(20 v).
- Rationale: stays harmonic, bounded, deterministic; amount maps monotonically to change.
- Alternatives: re-seeding the engine (not an amount); engine parameter (no engine declares one).

## D3 DEVELOPMENT
- Decision: odd statements (2nd, 4th, ...) of a tiled theme use the developed form; SEQUENTIAL moves statement k by
  (k mod 3) scale steps; inversion is diatonic around the first pitch.
- Rationale: statement-and-answer keeps the theme recognisable; mirrors existing TRANSFORM semantics.
- Alternatives: develop only in later sections (no effect for one-section themes); develop all statements (equal to TRANSFORM).

## D4 VOICING / CADENCE
- Decision: warn `mgl.compile.no_effect`.
- Rationale: chord events store pitch classes and engines voice chords; cadences are validated harmony. Generating
  either rewrites author-validated material.

## D5 One analysis for all surfaces
- Decision: `directiveNoEffectDiagnostics` (generator-free) used by compile and preview; the lint converts it to
  `lint.directive.no_effect` findings.
- Rationale: MG-620 precedent; preview already backs `mgl validate`, the studio editor and MCP validate.
