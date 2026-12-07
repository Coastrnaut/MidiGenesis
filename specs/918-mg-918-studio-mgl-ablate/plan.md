# Implementation Plan: `studio mgl ablate` and `studio plan set`

**Branch**: `feat/mg-917-919-music-inputs` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/918-mg-918-studio-mgl-ablate/spec.md`

## Summary

Two songless studio commands over a new Qt-free core module of plan-text rewrites: `mgl ablate` (the E02 statements,
clauses, track filter, sections and the flat, looped, no-theme and no-register rewrites, written as E02 writes plans)
and `plan set` (e03 edit_plan with set_section_item, first_item and the probe tracks). Text in, text out, never the
compiler. Equivalence is proven on development, synthetic and planted plans against texts produced once by the Python
functions themselves (imported from the unchanged scripts in a scratch oracle run).

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets); Python 3.12 only as the one-off oracle run recorded in
equivalence.md
**Primary Dependencies**: mg_core (`core/json.h`, `core/project.h` sha256Hex, std::regex with ECMAScript patterns
copied from E02/E03), mg_studio_cli (studio command registry, MG-917's command-scoped flags and file-input rows)
**Storage**: files named on the command line; fixtures under tests/fixtures/r7/plan
**Testing**: mg_core_tests case `r7_plan_rewrite_check` (CTest core.r7_mgl_ablate, core.r7_plan_set); cmake -P script
tests/r7/plan/plan_cli.cmake (CTest cli.r7_mgl_ablate, cli.r7_plan_set) on midigenesis_studio_core and midigenesis_ws
**Target Platform**: Windows x64 (primary); portable code, no platform calls
**Project Type**: CLI command family in a native desktop application
**Performance Goals**: none beyond interactive use (plans are a few KB)
**Constraints**: Qt-free core; deterministic (no clock, no draw); Python number formatting reproduced exactly (`:g`,
`:.2f`, round half to even); no absolute paths in output; never registered inputs
**Scale/Scope**: plan files up to the studio's input limit; 5 kinds, 5 params x 11 levels

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: C++/CMake; the Python oracle run is recorded evidence, not tooling |
| II Offline, deterministic core | pass: no network, clock or draw; module Qt-free |
| III Modular engines | pass: no engine touched; probe tracks name existing engines as text |
| IV Verified MIDI correctness | n/a: plan text only |
| V Test-first, evidence | pass: four CTests, oracle texts pinned by sha256, real-studio output fixtures with a regeneration check |
| VI Honest quality claims | pass: name mapping, opt-in probe and LF writing listed as known differences |
| VII Provenance, privacy | pass: file names and sha256 only |

Post-design re-check: unchanged (pass).

## Project Structure

### Documentation (this feature)

```text
specs/918-mg-918-studio-mgl-ablate/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/plan-rewrite-cli.md
├── equivalence.md        # oracle script, inputs by class, per-case verdicts, path-map row proposals
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/mgl/plan_rewrite.h   # statements, sections, ablate, planSet, formatG
src/mgl/plan_rewrite.cpp
src/cli/studio_music_inputs.cpp          # mgl ablate and plan set handlers and catalog rows (G3 file)
tests/r7/plan/plan_check.cpp             # core.r7_mgl_ablate, core.r7_plan_set
tests/r7/plan/plan_cli.cmake             # cli.r7_mgl_ablate, cli.r7_plan_set
tests/fixtures/r7/plan/                  # synthetic plans, expected oracle texts (sha256 + text), real CLI outputs
docs/lab/reference/cli/command-catalog.md, studio-action-audit.*, scripts/experiments/studio.py api block (generated)
```

**Structure Decision**: plan rewrites live in src/mgl beside the MGL tools but never call the compiler (E02 rewrites
plans that may not compile); handlers share MG-917's G3 command file.

## Complexity Tracking

| Item | Why needed | Simpler alternative rejected because |
|---|---|---|
| Own splitlines and Python number formatting | byte identity with E02/E03 texts | std::getline splits on \n only; printf %g differs from Python for exponents |
