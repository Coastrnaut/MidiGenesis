# Research: Licence register primary sources (MG-1738)

## R1 Where the rule lives
- Decision: in `distribution` (governance.distribution), which already validates every claim of distribution-claims.json.
- Alternatives: a new subcommand (new interface, more registration) or a Markdown scan of review-register.md (prose
  parsing, fragile; phase 2 retires prose police) rejected.

## R2 Primary source for FluidR3_GM
- Decision: the author's own README ("I hereby release Fluid under the MIT license, as described in COPYING"),
  SHA-256 2f92d462..06f9, as carried unchanged in Debian's fluid-soundfont-gm 3.1-5.3 (the reviewed package).
- Rationale: it is the licensor's own statement; the Debian `copyright` file is the packager's summary.
- Limitation: COPYING is not in the reviewed package; the README is the primary statement on record. No download to
  fetch more (owner rule).

## R3 Primary source for FluidSynth
- Decision: LICENSE of FluidSynth/fluidsynth at tag v2.6.3, SHA-256 20e50fe7..5d95 (already in register row 14).

## R4 Acceptance test
- Decision: the new test runs `distribution --self-test`, which checks the live register and every planted case.
