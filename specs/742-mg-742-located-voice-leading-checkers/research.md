# Research: Located voice-leading checkers (MG-742)

Sources: the frozen definitions (docs/lab/engineering/rounds/round6/contracts/theory-definitions.md, sha256
`c89e75d8...a9a8`), the fixture contract (theory-fixtures.md), the MG-728 contract `contracts/reference-cli.md` at
`695fa545`, and the product code `src/analysis/metric_voice.cpp`, `src/theory/voice_counterpoint_instruments.cpp`
(`checkFirstSpecies`, `checkInstrument`, `instrumentForTrack`). Nothing under `scripts/experiments/theory_reference/**` (`tests/r6/theory/reference/**` before the MG-728 move) was opened.

## R1. How can a voice.* metric equal a rate of located findings when its formula differs from the definitions?

- **Decision**: two readings in one API. The metric reading reproduces the version-1 formulas exactly (sonority stream,
  register-rank pairs, part medians, skyline lines) and reports located findings under its own rule ids
  (`metric.voice.*`, red-team M2) plus observation counts, a descriptive rate rather than a construct-validity claim;
  the definitions reading follows the frozen definitions on declared voices.
- **Rationale**: Q1 forbids changing the metrics; the definitions differ (role-order voices, D1 runs, D5 rests,
  octave-shift exception), so a single reading cannot satisfy both acceptance items.
- **Alternatives**: (a) re-define the metrics as rates of definitions findings: changes metric values, rejected (FR-008);
  (b) compare only approximately: does not detect a disagreement, rejected.

## R2. Where does the metric reading live?

- **Decision**: `src/analysis/metric_voice_findings.cpp`, with the private helpers of metric_voice.cpp
  (`pitchedOnsets`, `soundingAt`, `chordSoundingAt`) moved unchanged from the anonymous namespace into `detail::` and
  declared in `metric_families.h`. Declared in the public `include/midigenesis/theory/checkers.h`.
- **Rationale**: one helper code path for metric and findings, so counts cannot drift; theory never includes a private
  analysis header.
- **Alternatives**: copy the helpers (two implementations that can drift), rejected; derive the metric from the findings
  (changes metric_voice.cpp behaviour path; Q1 "sit beside"), rejected.

## R3. How is checkFirstSpecies reused?

- **Decision**: per D5-valid pair transition, call it on the two-note windows; `parallel-perfect` at index 1 marks the
  same-direction perfect-class repetition (classes 0, 7 by |h|, as `isPerfect` uses abs); the checker splits by class
  and removes octave shifts.
- **Rationale**: same predicate as definitions sections 3-4 apart from D5 (handled by the transition builder) and the
  octave-shift exception (handled after).
- **Alternatives**: own predicate (duplicate logic, the plan entry asks for reuse), rejected.

## R4. How is checkInstrument reused for range?

- **Decision**: build a temporary Track per voice and an InstrumentProfile with the voice's [low, high], all
  articulations, polyphony 1; keep only `range` issues; subtype from the pitch vs the bounds. Songs use
  `instrumentForTrack(role, program)` for the profile.
- **Rationale**: inclusive bounds are identical to definitions section 8.

## R5. How is the reference used without breaking independence?

- **Decision**: only through `check NOTES.json`; script path and Python executable passed by CMake as test arguments;
  non-zero exit = oracle failure; a source scan keeps the reference path out of product and test sources.
- **Rationale**: research red-team B5 and the MG-728 contract's independence rule.

## R6. What if a label contradicts the definitions?

- **Decision**: the product test keeps its own known-label-defects list (passage id + deciding definitions sentence)
  written from the definitions alone; each entry is reported to the lead; no checker change to fit a label.
- **Rationale**: the MG-728 contract allows the same for the reference, but its adjudication notes must not be read.

## R7. Bar and beat for songs

- **Decision**: `TimeMap::tickToBar` of the composition; tick stays primary. For 4/4 480-PPQ note lists the values
  equal definitions section 2.

## R8. Key, chord map and role order from a song (red-team M1)

- **Decision**: role order by pitch register (median pitch, highest first; drums excluded) unless an explicit track
  order is given; key per tick from `Composition::key` and `keyChanges` (`keyDeclared` false or a non-major/minor scale
  -> no key); romans derived from chord root and pitch classes by a declared quality table, because the R6-004 songs
  write chord symbols and the MGL harmony compiler sets `roman` only for roman input; a boundary across a key change is
  `key_change`.
