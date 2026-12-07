# Implementation Plan: E44 engine-family factor (`--engine-family`) (MG-897)

**Branch**: `feat/mg-897-e44-engine-family` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

The MGL compiler gains an optional engine family (default `declared`, which takes the unchanged code path). For every
non-muted ENGINE cell the family rule of docs/lab/engineering/rounds/round6/contracts/engine-families.md picks a
substitute engine from registry facts only (`gen::fallbackChain` positions 1 and 2 for primary/alternate; the first
ascending-id enabled engine registered for the role and outside chain[0..1] and the declared engine for contrast).
The substitute keeps only the cell parameters it declares (clamped, the MG-636 rule) plus `density_mode`, runs through
the existing per-section fallback, and the compiler counts engine, substituted, kept-declared, fallback and authored
cells. `studio validity matrix` (MGL `--input` only) and `studio reproduce` take `--engine-family`, pass it to the
compiler and add an `engine_family` result block only when the option is given, so every output without it is
byte-identical. The E44 analysis realises 24 songs x 5 seeds x 4 families (480) and reports the design check and
per-family coverage. Tests: `core.r6_engine_family`, `cli.r6_engine_family`, `research.r6_e44`.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets); Python 3 standard library (`python -I`) for the E44 analysis only
**Primary Dependencies**: mg_core generators registry and `gen::fallbackChain`/`runWithFallback` (MG-636), MGL compiler,
workspace legacy import, studio CLI (midigenesis_ws, midigenesis_studio_core)
**Storage**: none new (results are JSON on stdout; E44 run folder unchanged in layout)
**Testing**: CTest `core.r6_engine_family` (mg_core_tests check on tests/fixtures/album), `cli.r6_engine_family` (CMake
script on tests/r6/boundary_melody/songs/theme_lead.mgl with pinned pre-feature hashes), `research.r6_e44`
**Target Platform**: Windows x64
**Project Type**: core compiler option + CLI option + experiment analysis
**Performance Goals**: a family adds one registry lookup per cell; E44 480 calls at about 0.5 s each (about 4 min)
**Constraints**: Qt-free and offline core; default path byte-identical; no seam code-map file touched; no R6-004 song or
out/r6-holdout read by tests
**Scale/Scope**: about 250 lines C++, 150 lines of tests, 120 lines of Python changes

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: C++/CMake; Python only in scripts/experiments and its test |
| II Offline, deterministic core | pass: no network; same plan, seed and family give the same bytes; core stays Qt-free |
| III Modular engines | pass: engines unchanged; the family only chooses among registered engines |
| IV Verified MIDI correctness | pass: realisations go through the unchanged writer; pinned default hashes |
| V Test-first, evidence | pass: three CTests, pinned pre-feature hashes, simulated and bounded real E44 runs |
| VI Honest quality claims | pass: the family is a design factor, never tuned on output; counts reported, no drops |
| VII Provenance, privacy | pass: family named in every result that used one; no personal data |

Post-design re-check: unchanged (pass).

## Project Structure

### Documentation (this feature)

```text
specs/897-mg-897-e44-engine-family-factor-engine-family-on/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/engine-family-cli.md
├── checklists/requirements.md, checklists/review.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/generators/engine_limits.h   # EngineFamily, names, familyEngine()
src/generators/engine_limits.cpp
include/midigenesis/mgl/compiler.h               # CompileOptions.engineFamily, FamilyCounts
src/mgl/compiler.cpp                             # ENGINE cell substitution and counts
include/midigenesis/mgl/replay.h, src/mgl/replay.cpp            # replayPlan(..., engineFamily)
include/midigenesis/workspace/legacy_import.h, src/workspace/legacy_import.cpp  # readLegacy(..., family)
src/cli/studio_core.h, src/cli/studio_core.cpp   # --engine-family -> params, input import
src/cli/studio_validity.cpp                      # matrix: refusal, engine_family block, schema, example
src/cli/studio_reproduce.cpp                     # reproduce: param, block, schema, examples
scripts/experiments/e44/analysis.py              # 480 design, family report
tests/r6/e44/test_e44.py                         # 480 simulated, bounded dry run
tests/r6/engine_family/engine_family_check.cpp   # core.r6_engine_family
tests/r6/engine_family/engine_family_cli.cmake   # cli.r6_engine_family
tests/core/CMakeLists.txt, tests/cli/CMakeLists.txt
docs (generated): command catalog, CLI reference, parity map, studio client API
```

**Structure Decision**: the family rule lives beside `fallbackChain` in engine_limits (the registry-fact helpers), the
substitution in the compiler's ENGINE cell branch (the only place an engine is chosen for a cell), and the CLI only
threads the option. No file of tests/r6/seams/seam_contract_frozen.cmake's code map is touched.

## Complexity Tracking

None.
