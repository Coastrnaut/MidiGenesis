# Implementation Plan: TENSION and CADENCE realisation (MG-673, R6-013)

**Branch**: `feat/mg-673-tension-cadence` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/673-mg-673-tension-and-cadence-realisation/spec.md`

## Summary

The MGL compiler realises a section TENSION curve in density, register and dynamics (adding a density and register
shaping step to the MG-637 dynamics and tension-tone step), hands every ENGINE run a position-in-form cue (section
index and count, declared tension, declared cadence points inside the span) that the narrative-energy and
phrase-architecture engines read, checks every declared cadence point after realisation, and flags every declared
TENSION or cadence point that does not act as a `mgl.compile.no_effect` warning (declared-not-realised). Plans
without TENSION and CADENCE keep their bytes. Two named core tests compile planted plans: TENSION planted on the
frozen R6-004 songs (`core.r6_tension_realised`, Spearman >= 0.7 per song) and planted CADENCE plans
(`core.r6_cadence_realised`, every cadence point met; unrealisable cases flagged).

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets), Python only for evidence hashing (`python -I`)

**Primary Dependencies**: none new; mg_core only (generators, mgl, analysis untouched)

**Storage**: N/A (in-memory compile; fixtures read from `tests/fixtures/r6/main/songs`)

**Testing**: CTest; standalone core check programs in `tests/core_standalone/`, registered in `tests/core/CMakeLists.txt`
(area CMakeLists; also run by the core-only presets at the gate)

**Target Platform**: Windows x64 (windows-msvc-release; the gate builds windows-msvc-core-release)

**Project Type**: library (Qt-free core) with CLI/MCP front ends that surface compile diagnostics unchanged

**Performance Goals**: realisation steps are O(n log n) per cell; the named tests run in under 30 s Release

**Constraints**: Qt-free core; offline (no network, no provider, 0 USD); deterministic per seed; songs without the fields
byte-identical; no new diagnostic or exit code

**Scale/Scope**: 3 source files named by the prompt plus `src/generators/tension.cpp`, `src/mgl/directives.cpp` and two
headers; 2 new tests

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Check | Status |
|-----------|-------|--------|
| I Native Windows toolchain | MSVC + CMake presets only | pass |
| II Local-first, offline, deterministic core | Qt-free mg_core; seeded substreams; no I/O beyond fixtures in tests | pass |
| III Modular engines | engines read an optional cue; engines that ignore it are unchanged | pass |
| IV Verified MIDI correctness | notes stay in register, no duplicate (start, pitch) per track, durations > 0 | pass |
| V Test-first | named tests written and run red before the implementation | pass |
| VI Honest measurable quality | realised index is a measured surface descriptor, not a perceived-tension claim; no listening | pass |
| VII Provenance, privacy, license | fixtures are the project's own R6-004 songs; no credentials in evidence; MIT kept | pass |

Re-check after Phase 1: pass (no new dependency, no Qt include, no network).

## Project Structure

### Documentation (this feature)

```text
specs/673-mg-673-tension-and-cadence-realisation/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/realisation.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/generators/math.h        # FormCue, CadenceCue; StrategyInput::form
include/midigenesis/generators/tension.h     # applyTensionShape declaration
src/generators/tension.cpp                   # applyTensionShape (density + register)
src/generators/narrative_energy.cpp          # ne_* targets shifted by the declared tension offset
src/generators/phrase_architecture.cpp       # phrase_* cadence arrival at the cue's cadence points
include/midigenesis/mgl/directives.h         # cadenceMet, tensionRealisationDiagnostics declarations
src/mgl/directives.cpp                       # cadenceMet; TENSION declared-not-realised warnings
src/mgl/compiler.cpp                         # cue construction, shape step, per-point cadence check and flag
tests/core_standalone/r6_tension_realised_check.cpp
tests/core_standalone/r6_cadence_realised_check.cpp
tests/core/CMakeLists.txt                    # registers core.r6_tension_realised, core.r6_cadence_realised
```

**Structure Decision**: single library project; changes stay in mg_core modules `generators` and `mgl` (Qt-free).

## Design

1. **Position-in-form cue** (`gen::FormCue` in `StrategyInput::form`): `sectionIndex`, `sectionCount`, `tension`
   (optional), `cadences` (`CadenceCue`: start, end, type, root pc, target pcs). Filled by the compiler for every
   ENGINE cell; default-constructed elsewhere. No engine besides `ne_*` and `phrase_*` reads it, so their output is
   unchanged (FR-004).
2. **Narrative energy** (`narrative_energy.cpp`): when `form.tension` is finite and not 0.5, each per-bar component
   target t becomes clamp(t + (tension - 0.5), 0, 1) after `targetCurve` (same random draws).
3. **Phrase architecture** (`phrase_architecture.cpp`): for each cue cadence inside the engine span, the last note
   starting inside the cadence chord moves to the nearest candidate pitch with a target pitch class and is held to
   the chord end (authentic and deceptive: the note before it becomes the adjacent scale step), applied before the
   chord-snap step, using the engine's own candidate pitches.
4. **Tension shape** (`gen::applyTensionShape`, `tension.cpp`), run by the compiler after MG-637 `applyTension` on
   pitched ENGINE cells only, with its own substream `mgl/<track>/<section>/tension_shape`; d = clamp(t) - 0.5,
   share s = |d| (<= 0.5); no-op for d = 0, NaN, drums and percussion:
   - density: onset groups (notes with the same start). d < 0: remove round(s * E) of the E groups whose onset is
     not a strong beat and not the first onset of its bar (seeded choice). d > 0: split round(s * E) of the E groups
     whose shortest note lasts at least two sixteenths into two halves at the same pitch (skipping a half whose
     (start, pitch) is taken).
   - register: k = round(s * N) of the N notes move one octave up (d > 0) or down (d < 0), seeded choice among the
     notes whose target pitch is inside [low, high] and not taken at the same start.
5. **Cadence check** (`mgl::cadenceMet`, `directives.cpp`): per role as in User Story 2 scenario 1 (line roles: last
   note in the cadence chord has a target pc; bass: first note is the root; other pitched: highest onset note has a
   target pc). Returns met / not met / no note.
6. **Flags** (FR-006): `tensionRealisationDiagnostics(doc, arrangement)` in `directives.cpp` warns at
   `/sections/<i>/tension` when a section with finite TENSION != 0.5 has no unmuted ENGINE cell ("declared but not
   realised: no ENGINE track plays the section") or only drum/percussion ENGINE cells ("realised as dynamics only:
   no pitched ENGINE track; density and register are not realised"). The compiler records `cadenceMet` per cadence
   point and pitched ENGINE cell after `applyCadence`; a point with at least one such cell where no cell has a note
   in the cadence chord, or where a cell with a note misses its target, gets one warning at `/harmonies/<h>/cadences`
   ("CADENCE <TYPE> at score bar <n> is declared but not realised: <reason, tracks>").
   Both use `mgl.compile.no_effect`, severity warning (exit code unchanged).
7. **Hashes**: songs without TENSION and CADENCE never enter the new code paths (FR-007). Songs with TENSION != 0.5
   change (the shape step); songs with CADENCE whose lead uses a `phrase_*` engine may change. Pinned fixtures that
   move are re-pinned in the same commit and listed with old and new hash in `Known issues` below and in the
   evidence README (FR-008).

## Planted fixtures and seeds (fixed before implementation, FR-010)

- TENSION: every R6-004 song in `tests/fixtures/r6/main/songs/main-01.mgl` .. `main-24.mgl` with at least four sections
  and at least one pitched ENGINE track that plays at least four sections. For a song with n sections, the planted
  values are v_j = 0.1 + 0.8 * j / (n - 1), j = 0..n-1, assigned to section i as v_{p(i)} with p(i) = (i * 3 + k) mod n
  when gcd(3, n) = 1, else p(i) = (n - 1 - i + k) mod n, k = song number mod n (a fixed scramble, so the planted
  curve is not the energy curve). Each SECTION statement gets `TENSION v` added inside its braces. Seeds 1, 2, 3.
- Realised index (spec FR-003): per pitched track with ENGINE material (track ENGINE not replaced by an IN-block THEME,
  or an IN-block ENGINE) and section where it sounds: D = distinct onset ticks / bars, R = mean pitch, V = mean
  velocity, each relative to the track's mean over its sections (ratio for D and V, difference for R); section
  component = mean over sounding tracks; ranks over sections (average ties); index = mean of the three ranks; Spearman with the declared values >= 0.7 per song and seed; each
  component Spearman > 0.
- CADENCE: planted plans in the test source: keys C_MAJOR, G_MAJOR, F_MAJOR, D_MINOR; goals AUTHENTIC (I | IV | V | I),
  HALF (I | IV | ii | V), PLAGAL (I | V | IV | I), DECEPTIVE (I | IV | V | vi) (minor key: the matching i/iv/V/VI
  forms); one 8-bar section (cadence points at bar 4 = phrase end and bar 8 = section end); tracks LEAD (melody
  engine), BASS, KEYS (chord engine), plus variants with LEAD on `phrase_sentence` and on `ne_piecewise_target`;
  seeds 1..5. Negative cases: TENSION on a theme-only section, on a drums-only section; CADENCE where the only pitched
  ENGINE track has `DENSITY 0` in the section.

## Assumptions

- `mgl.compile.no_effect` is the declared-not-realised carrier (clarification Q4); no new code, no new exit code.
- THEME cells are not reshaped (clarification Q5); the song engine path (`composeSong`) is unchanged.
- "Strong beat" is `gen::isStrongBeat`; "two sixteenths" is half a beat of the bar's meter.
- The realised index is a descriptor of the realisation, not a perceptual claim (constitution VI).
- An unrealisable cadence point is detected per compiled cell before later global passes; the test re-checks the
  final composition.

## Evidence and privacy

- Evidence under `.autonomy/evidence/MG-673/<UTC stamp>/`: README with command, exit code, log sha256 and revision per
  run; logs have the home directory replaced by `%USERPROFILE%` before hashing; no credentials (FR-011).

## Known issues

- Pinned hashes of fixtures with TENSION change by design; re-pinned fixtures are listed here during implementation.

## Complexity Tracking

No constitution violations.
