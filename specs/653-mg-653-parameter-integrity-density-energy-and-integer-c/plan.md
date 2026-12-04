# Implementation Plan: Parameter integrity: density, energy and integer checks

**Branch**: `feat/mg-653-parameter-integrity` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/653-mg-653-parameter-integrity-density-energy-and-integer-c/spec.md`

## Summary

Close the two silent-ignore defects of C03-R2 / mismatch item 15. (1) The six catalogue drum engines get a continuous,
monotone velocity response to `energy` on top of the existing pattern thresholds, pivoting at the default 0.7 so the
default output (and every pinned default-parameter fingerprint) is unchanged; their catalogue version becomes 2; an
opt-in `velocity` parameter scales every hit. (2) One shared CLI parameter parser (`src/cli/param_parse.cpp`) parses
numbers completely, refuses malformed and duplicate items (exit 2), rounds fractional values down where only whole
numbers act with a `cli.param_rounded` / `cli.option_rounded` warning (exit 5 under `--strict`), reports values with no
effect (`cli.param_no_effect`) and writes a deterministic parameter record (`--manifest`). Used by `midigenesis preview`
(params, `--seed`, `--bars`, `--start-bar`) and `midigenesis generate` (`--seed`, `--tempo`).

## Technical Context

**Language/Version**: C++20 (MSVC, VS 2026 local presets), CMake presets

**Primary Dependencies**: mg_core only (Qt-free); no new dependency

**Storage**: optional JSON parameter record written by `--manifest` (atomic write through the existing core file helper)

**Testing**: `core.r6_energy_response` (mg_core_tests program `r6_energy_response_check`), `cli.r6_param_integrity`
(CMake script driving the `midigenesis` binary, writes a transcript); existing `core.chord_aware_engines` updated

**Target Platform**: Windows x64 native

**Project Type**: library (mg_core generators) + command line (`midigenesis`)

**Performance Goals**: the no-effect check costs one extra preview run per non-default parameter (preview of 4 bars,
milliseconds)

**Constraints**: Qt-free core; `midigenesis` links exactly mg_core; offline, 0 USD; no new exit codes

**Scale/Scope**: 6 drum engines, 1 CLI command family (preview) plus 2 options of generate

## Design

### D1 Drum energy response (FR-001..FR-003, FR-005)

`generateDrums` (src/generators/rhythm_arrangement.cpp) scales every hit velocity by
`f(e) = 1 + 0.5 * (e - 0.7)` (0.65 at 0, 1.0 at 0.7, 1.15 at 1.0) times the `velocity` scale, then rounds
(`std::lround`) and clamps to 1..127. At e = 0.7 and scale 1.0 the factor is exactly 1.0, so `lround(v * 1.0) == v`
and default outputs are byte-identical. The random draws are unchanged (scaling happens after jitter), so onsets and keys
depend only on the existing thresholds. On the 0.1 grid each step changes the factor by 0.05, i.e. at least 1.5 velocity
units on the softest hits (ghost snare 30), so every adjacent pair differs. The six drum strategies are registered with
version 2 and the `energy` description is extended: "every value also scales hit velocities continuously (x0.65 at 0,
x1.0 at the default 0.7, x1.15 at 1)" in front of the unchanged per-style threshold text.

### D2 Velocity parameter (FR-004)

`DrumSpec` gains `double velocityScale = 1.0`. Drum strategies declare
`{"velocity", 0.25, 1.5, 1.0, "...", false, true}` (opt-in: the discovery lab keeps sampling only `energy`). The MCP
`rhythm.drums` tool is unchanged (it passes energy, which now acts).

### D2a Song engine switch (FR-004a)

`DrumSpec` gains `bool energyVelocity = true`; the drum strategies declare
`{"energy_velocity", 0, 1, 1, ..., integer true, optIn true}`. `composeSong` (src/generators/song.cpp) sets
`energy_velocity = 0` for engines that declare it, because it already scales every engine's velocities by
`0.75 + 0.35 x section energy`; this keeps every song-engine output (round-1 references, regression library, the Round 2
comparative report cells, evolution runs) byte-identical. MGL compile, MCP and catalogue runs keep the default 1.

### D2b MGL section ENERGY (FR-004b)

The MGL compiler (src/mgl/compiler.cpp) hands a section ENERGY to engines declaring `energy`; for engines that also
declare `energy_velocity` it sets `energy_velocity = 0` unless the track gives it, so compiled plans keep their pins
(corpus, Round 2 benchmark arms A1/A2 which compile MGL). `PARAM energy` values and `PARAM energy_velocity = 1` act.
Measured during implement: without this rule 4 sampled Round 2 benchmark cells (A0..A3, P030, seed 2026), the MGL
corpus, round-1 references, the regression library and the round5 journeys changed.

### D3 Shared CLI parameter parser (FR-006..FR-011)

New `src/cli/param_parse.h/.cpp` (namespace `mg::cli`, compiled only into `midigenesis`):

- `parseNumber(text)`: `std::strtod` must consume the whole text, result finite, no leading/trailing space; else none.
- `parseParamItems(text)`: split on `,`, require `NAME=VALUE`, number per value, reject duplicates; failure = usage (2).
- `ParamRecord` with entries (kind, name, requested text, requested, effective, action, code) and `toJson()`.
- `resolveParam(spec, requested, strict)`: range check on the requested value (`registry.param_range`, exit 5); when
  `spec.integer || spec.truncated` and the value is fractional, effective = floor, action `rounded`, warning
  `cli.param_rounded`, or failure with exit 5 under strict.
- `wholeOption(name, text, strict, record)`: number required (else exit 2), fractional -> floor with `cli.option_rounded`
  (exit 5 under strict); returns the effective integer.

`cmdPreview` uses them; after the run, for every param whose effective value differs from its default it reruns the
preview with that param removed and compares fingerprints; equal -> `cli.param_no_effect` warning and action
`no_effect`; a param equal to its default -> action `default`. Warnings go to stderr as
`warning: [code] message`. `--manifest FILE` writes `ParamRecord::toJson().dump(1)` via `writeTextAtomic`; failure exit 3.
`--strict` is a flag. `cmdGenerate`/`requestFrom` use `wholeOption` for `--seed` and `parseNumber` for `--tempo`.

### D4 Tests

- `tests/core_standalone/r6_energy_response_check.cpp`: for each drum engine: grid sweep 0.0..1.0 (step 0.1),
  adjacent fingerprints differ (60 pairs), 0.1 vs 0.4 differ, total velocity non-decreasing, total and mean higher at 1.0 than at 0.0, default
  fingerprint equals the pinned pre-feature value (pins recorded from the build before the change), version == 2,
  description mentions the velocity response, `velocity` 0.5 vs 1.5 same onsets/keys and higher mean, `velocity` 1.0
  equals absent, `velocity` 3.0 refused `registry.param_range`, `velocity` is opt-in.
- `tests/cli/r6_param_integrity.cmake`: runs the CLI cases of User Stories 3-5, checks exit codes and output patterns,
  parses the manifest, compares two manifests byte for byte, and writes the transcript `r6_param_integrity.log` in the
  build test folder (copied into evidence).
- Evidence under `.autonomy/evidence/MG-653/`: named-test ctest log, the `cli.r6_param_integrity` transcript, the
  full Release ctest log and a manifest with command, exit code, log sha256 and revision.
- `core.chord_aware_engines` step `drum_energy`: compares pattern fingerprints (onsets and keys, velocities ignored), so
  it keeps checking the documented thresholds while velocities now move.

## Files

- src/generators/rhythm_arrangement.cpp, include/midigenesis/generators/generators.h (DrumSpec), src/generators/catalog.cpp,
  src/generators/song.cpp (energy_velocity 0 in the full-song engine), src/mgl/compiler.cpp (section ENERGY rule)
- src/cli/param_parse.h, src/cli/param_parse.cpp (new), src/cli/main.cpp, src/CMakeLists.txt (append
  `cli/param_parse.cpp` to `add_executable(midigenesis ...)`; still links only mg_core)
- tests/core_standalone/r6_energy_response_check.cpp, tests/cli/r6_param_integrity.cmake, tests/CMakeLists.txt,
  tests/core_standalone/chord_aware_engines_check.cpp
- docs: docs/catalog note if a catalogue doc lists drum versions; tasks/evidence under `.autonomy/evidence/MG-653/`

## Data and fixtures

Parameter grid (energy 0.0..1.0 step 0.1; velocity 0.5/1.0/1.5) on one fixture song: the catalogue fixture context
(D minor, 128 BPM, 4/4, i-VI-III-VII), 4 bars, register 35..81, seed 7. No new fixture files.

## Constitution Check

- I Native Windows toolchain: MSVC + CMake presets only. PASS
- II Local-first, offline, deterministic core: engine change in mg_core, deterministic; no network. PASS
- III Modular engines: drum engines keep their ids; version bump marks the change. PASS
- IV Verified MIDI correctness: velocities clamped 1..127; onsets unchanged. PASS
- V Test-first: both named tests written before the implementation they guard. PASS
- VI Honest quality: removes silent ignores; no-effect values reported. PASS
- VII Provenance/privacy: records hold no paths or personal data; MIT license untouched. PASS

## Assumptions

- A1 Rounding = round down to the whole number the engine plays (as MGL `density`); no accepted value changes its music.
- A2 The pivot 0.7 equals the declared default, so catalogue fixture fingerprints, the MCP default and MGL songs whose
  drum sections run at energy 0.7 keep their hashes; MGL songs whose drum sections declare another ENERGY change
  (versioned fixture change, clarification Q2); every re-pinned golden is listed in the evidence.
- A3 The prompt names src/generators/percussion_composition.cpp and groove_algorithms.cpp. Neither has a parameter
  defect: the `pc_*` engines declare no parameters and the `gv_*` engines declare only the real-valued `amount`. The
  dead zone is in `generateDrums` (src/generators/rhythm_arrangement.cpp, inventory C03-R2), the fractional handling is
  in the CLI (src/cli/main.cpp) and the parameter declarations are in src/generators/catalog.cpp; the plan changes those
  files instead (deviation recorded in Known issues and the report).
- A4 The no-effect check compares with the default-valued run (same seed, context, other params); only `preview`.
- A5 `--strict` covers rounding only; the no-effect report never changes the exit code.
- A6 Warnings format: `warning: [code] message` on stderr (existing CLI style for errors is `error: [code] message`).

## Known issues

- K1 File-list deviation from the prompt (A3).
- K4 MGL section ENERGY on drum tracks stays threshold-only by default (FR-004b) to keep the preregistered Round 2
  benchmark reproducible; switching the default is a versioned change of registered results and needs an owner decision
  (proposed follow-up: a Round 6 item that regenerates round2-comparative-tuning.json with a before/after note).
- K3 (analyze U1, MEDIUM) The no-effect example in US4 scenario 1 is confirmed or replaced by a confirmed one during implement.
- K2 The full-song engine keeps the threshold-only drum response by design (FR-004a): its own section dynamics already
  make every energy value act on velocities. MGL fixtures whose drum tracks run at a section ENERGY other than 0.7 change
  (versioned fixture change, Q2); each re-pinned fixture is listed in the evidence.

## Project Structure

```text
specs/653-mg-653-parameter-integrity-density-energy-and-integer-c/
├── plan.md, research.md, data-model.md, quickstart.md, contracts/cli-param-integrity.md, checklists/, tasks.md
src/generators/rhythm_arrangement.cpp, src/generators/catalog.cpp, include/midigenesis/generators/generators.h
src/cli/param_parse.{h,cpp}, src/cli/main.cpp, src/CMakeLists.txt
tests/core_standalone/r6_energy_response_check.cpp, tests/cli/r6_param_integrity.cmake, tests/CMakeLists.txt
```

**Structure Decision**: existing single-project layout (core library + CLI).
