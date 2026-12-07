# Implementation Plan: `studio lab control` and `studio lab perturb`

**Branch**: `feat/mg-917-919-music-inputs` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/919-mg-919-studio-lab-control-and-perturb/spec.md`

## Summary

Two songless studio commands over two new Qt-free core modules: `lab control` (E59 shape, triad, make_control over the
core RandomStream, written by MG-917's writeControl) and `lab perturb` (E64 perturb with an exact port of Python's
random.Random, rebuilt and written by MG-917's rebuild/write; and E02's section swap with red_team_swap's pair rule over
MG-918's plan sections). Equivalence is proven on songs realised by the real studio from development plans, plus
synthetic and planted songs, against sha256 values produced once by the Python functions themselves.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets); Python 3.12 only for the one-off oracle run recorded in equivalence.md
**Primary Dependencies**: mg_core (`midi/smf_doc.h` from MG-917, `mgl/plan_rewrite.h` from MG-918, the core
RandomStream used by E59 through stats.RandomStream, `core/project.h` sha256Hex), mg_studio_cli
**Storage**: files named on the command line; fixtures under tests/fixtures/r7/lab (expected sha256) and MG-917's
real-studio SMF fixtures under tests/fixtures/r7/smf
**Testing**: mg_core_tests case `r7_lab_check` (CTest core.r7_lab_control, core.r7_lab_perturb); cmake -P script
tests/r7/lab/lab_cli.cmake (CTest cli.r7_lab_control, covering both commands on both hosts)
**Target Platform**: Windows x64 (primary); portable integer and IEEE double arithmetic only
**Project Type**: CLI command family in a native desktop application
**Performance Goals**: none beyond interactive use
**Constraints**: Qt-free core; deterministic seeded draws only; Python semantics (round half to even, floor division,
random.sample's set-size rule) reproduced; never registered inputs
**Scale/Scope**: songs within the SMF reader limits

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: C++/CMake; the oracle run is recorded evidence |
| II Offline, deterministic core | pass: seeded draws only, no clock or network; modules Qt-free |
| III Modular engines | pass: no engine touched |
| IV Verified MIDI correctness | pass: written through MG-917's writers, byte-pinned against the Python writers |
| V Test-first, evidence | pass: three CTests, a draw test of the random port, pinned sha256 values |
| VI Honest quality claims | pass: name mapping and the private random port listed as known differences |
| VII Provenance, privacy | pass: file names and sha256 only |

Post-design re-check: unchanged (pass).

## Project Structure

### Documentation (this feature)

```text
specs/919-mg-919-studio-lab-control-and-perturb/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/lab-inputs-cli.md
├── equivalence.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/generators/lab_controls.h, src/generators/lab_controls.cpp   # E59 shape and controls
include/midigenesis/analysis/lab_perturb.h, src/analysis/lab_perturb.cpp         # E64 perturb, PyRandom, E02 swap
src/cli/studio_music_inputs.cpp                                                  # lab control and lab perturb handlers
tests/r7/lab/lab_check.cpp                                                       # core.r7_lab_control, core.r7_lab_perturb
tests/r7/lab/lab_cli.cmake                                                       # cli.r7_lab_control
tests/fixtures/r7/lab/                                                           # synthetic songs, expected oracle values, real CLI outputs
```

**Structure Decision**: controls are generators (they make music), perturbations are analysis instruments; both reuse
MG-917's event model and MG-918's plan sections; handlers share the G3 command file.

## Complexity Tracking

| Item | Why needed | Simpler alternative rejected because |
|---|---|---|
| Private PyRandom | E64's perturbations come from Python's random.Random; the shared port (MG-898) is not yet on main | waiting for MG-898 would block the group; the private copy is replaced when it lands |
