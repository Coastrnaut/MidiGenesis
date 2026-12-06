# Implementation Plan: Boundary-aware melody engine

**Branch**: `feat/mg-739-760-diag-boundary` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/760-mg-760-boundary-aware-melody-engine/spec.md`

## Summary

Add an engine mode (`default` | `boundary-aware`) to MGL compilation. In boundary-aware mode the compiler runs a new
deterministic generator step on each pitched lead ENGINE cell: the last note of the cell moves to the nearest closing
tone in the register (cadence-cue targets at the cell end, else the tonic) and is held to the cell end. The step reads
only the MG-673 position-in-form cue (`gen::FormCue`), the cell span and the key, and draws no random numbers. The mode
is selected by `--engine-mode` on `midigenesis mgl compile` and `midigenesis_ws studio reproduce`. A CMake governance
check proves no generator source names a held-out measure (MG-756 seam metrics, cadence classifiers).

## Technical Context

**Language/Version**: C++20 (MSVC), CMake

**Primary Dependencies**: mg_core generators (`src/generators/melody.cpp`, `include/midigenesis/generators/math.h`), MGL compiler (`src/mgl/compiler.cpp`, `include/midigenesis/mgl/compiler.h`), CLI (`src/cli/mgl_cli.cpp`, `src/cli/studio_reproduce.cpp`)

**Storage**: N/A

**Testing**: `core.r6_boundary_melody` (mg_core_tests program), `governance.r6_boundary_engine_heldout` (cmake -P script), `cli.r6_engine_mode_flag` (cmake -P script driving `midigenesis` and `midigenesis_studio_core`)

**Target Platform**: Windows x64

**Project Type**: desktop app with Qt-free core and CLI

**Performance Goals**: the step is O(notes) per cell; no measurable compile-time change

**Constraints**: Qt-free core; default mode byte-identical; no new RNG draws; no new diagnostic or exit codes

**Scale/Scope**: one generator function, one compile option, two CLI flags, three tests

## Constitution Check

- I toolchain: C++/CMake only, the governance check is a CMake script PASS. II offline deterministic core: pure
  function, no I/O, no RNG PASS. III engines: opt-in mode, default untouched, engine registry unchanged PASS. IV MIDI
  correctness: notes stay inside the register and the cell, no duplicates PASS. V test-first: the three tests are written
  and fail before the step PASS. VI honest claims: no quality claim; E17 measures it PASS. VII provenance/MIT: no copied
  music PASS. Qt-free core boundary: generators and mgl stay in mg_core; cli links mg_core only. Post-design: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/760-mg-760-boundary-aware-melody-engine/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/engine-mode.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/generators/math.h    # enum EngineMode, engineModeName/engineModeFromName, applyBoundaryClose
src/generators/melody.cpp                # applyBoundaryClose (the boundary step)
include/midigenesis/mgl/compiler.h       # CompileOptions::engineMode
src/mgl/compiler.cpp                     # call the step on pitched lead ENGINE cells after the cadence step
src/cli/mgl_cli.cpp                      # mgl compile --engine-mode
src/cli/studio_reproduce.cpp             # studio reproduce --engine-mode; JSON engine_mode
tests/r6/boundary_melody/boundary_melody_check.cpp   # core.r6_boundary_melody (mg_core_tests program)
tests/r6/boundary_melody/heldout_check.cmake         # governance.r6_boundary_engine_heldout
tests/r6/boundary_melody/engine_mode_flag.cmake      # cli.r6_engine_mode_flag
tests/r6/boundary_melody/songs/*.mgl                 # planted multi-section songs
```

**Structure Decision**: the step lives with the melody engine family in src/generators (Qt-free core) and is invoked
by the compiler, which already owns the cue; the CLIs only pass the option.

## Design

1. `enum class EngineMode { Default, BoundaryAware }` with `engineModeName` (`default`, `boundary-aware`) and
   `engineModeFromName` (refuses other values with `gen.engine_mode` usage text; the CLIs map it to their usage exit 2).
2. `gen::applyBoundaryClose(std::vector<Note>& notes, const FormCue& form, const Context& ctx, Tick cellEnd, int low, int high)`:
   - no notes: unchanged. Last note = greatest start; ties: highest pitch.
   - closing set = target pcs of a `form.cadences` entry with `end == cellEnd` (the last such), else `{ctx.key.tonic}`.
   - candidate pitches in [low, high] with a closing pc, ordered by |p - last.pitch| then lower pitch; skip a pitch
     already sounding a note with the same start in the cell. None: unchanged.
   - move the note to the first candidate and set duration = cellEnd - start (a note starting at cellEnd is impossible:
     cell notes are clipped to [s0, s1)).
   - no random numbers, no other note touched.
3. Compiler: `CompileOptions::engineMode` (default `Default`). After the cadence loop of an ENGINE cell, when the mode
   is `BoundaryAware` and `at.role == TrackRole::Lead`, call the step with `in.form`, `ctx`, `s1`, `in.low`, `in.high`.
   The cadence check of MG-673 already ran before, so its diagnostics are unchanged; THEME cells are untouched.
4. CLI: `midigenesis mgl compile ... [--engine-mode default|boundary-aware]` (usage exit 2 on another value);
   `studio reproduce` gains param `engine_mode` (same values; `studio.usage.engine_mode`, exit 2), passes it to the
   compile and reports `engine_mode` in its JSON (always present, `default` when not given). The command catalog, the
   studio action audit and the catalog count markers are regenerated.
5. Held-out list (FR-004/FR-009/FR-011), checked by `heldout_check.cmake`. It was widened after the MG-756 red team (M1, M2). Headers: `analysis/seam_metrics.h`, `theory/checkers_harmony.h`. Functions (public API only):
   - the seam metrics: `seamReport`, `seamReportToJson`, `seamMetricIds`;
   - the registry entry points: `computeFamilyMetrics`, `computeAllMetrics`, `registryReport`;
   - the cadence classifier and checkers: `classifyCadence`, `checkCadences`, `checkCadencesChordMap`, `checkCadencesRealised`, `checkCadencesRealisedWithKey`;
   - the key estimator: `estimateKey`;
   - any `"seam.` id filter.

   Tier A (`src/generators/**`, `include/midigenesis/generators/**`) also forbids `cadenceMet`. Tier B (the engine path: `src/mgl/compiler.cpp`, `src/mgl/replay.cpp`, `src/cli/mgl_cli.cpp`, `src/cli/studio_reproduce.cpp`) allows `cadenceMet`: compiler.cpp calls it for the MG-673 diagnostic only, and its result never reaches the boundary step. Each pattern has a planted self-test. Each listed function must still be declared in `include/**` or `src/analysis/*.h`; `computeFamilyMetrics` lives in the internal src/analysis/metric_families.h. The two closing seam metrics are true by construction for this arm and are never cited as evidence (FR-011).

## Fixtures and seeds (fixed before implementation)

- R6-004 songs: the 24 `tests/fixtures/r6/main/songs/main-NN.mgl`, seeds 1-3, compiled in both modes: default-mode SMF
  bytes equal to the compile without any mode option; boundary-aware: every non-lead track byte-identical to default,
  every lead ENGINE cell meets the closing rule where placeable, rerun byte-identical.
- Planted songs `tests/r6/boundary_melody/songs/`: `two_sections.mgl` (verse/chorus, lead ENGINE, no CADENCE: tonic
  closing), `cadence_end.mgl` (a CADENCE AUTHENTIC at the end of section 1: target-pc closing), `narrow_register.mgl`
  (lead REGISTER without a closing pc: unchanged, compile ok), `theme_lead.mgl` (lead THEME: unchanged).

## Traceability

| Scenario | Test | Evidence |
|---|---|---|
| US1 1-6 (closing, cadence targets, determinism, default identity, unplaceable, other parts identical) | core.r6_boundary_melody | .autonomy/evidence/MG-760/<run>/test-core.log |
| US2 1-4 (flag on compile and reproduce, unknown value, JSON engine_mode, equal sha256) | cli.r6_engine_mode_flag | .autonomy/evidence/MG-760/<run>/test-cli.log |
| US3 1-3 (no held-out reference, planted reference caught, list exists) | governance.r6_boundary_engine_heldout | .autonomy/evidence/MG-760/<run>/test-heldout.log |

Each evidence entry records command, exit code, log sha256 and revision.

## Assumptions

- MG-756 (seam metrics) is on main before implement; until then this plan names its frozen API (contract
  specs/756-.../contracts/seam-api.md on feat/mg-745-876-theory-followons) and the existence check waits for it.
- "Lead" = `TrackRole::Lead` cells (the melody family); other roles unchanged (MG-766 adds transitions).
- The closing tone is the tonic when no cadence cue ends at the cell end (key tonic of the song key; modulations are
  not modelled in FormCue).
- R6-004 songs and pinned fixtures compile with the default mode, so their hashes are unchanged by construction; the
  core test checks this on the planted songs and the existing regression suites guard the rest.

## Known issues

- None yet.
