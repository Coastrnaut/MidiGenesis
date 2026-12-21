# Implementation Plan: What the directions of a plan really change

**Branch**: `feat/g-engines-5` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

A new report compiles the plan once as written and once without each direction, and compares the notes and controllers. It also reads
the ends of energy ramps and the chords of cadences from the notes. Sound rules 3, chosen by number, keep TENSION away from the
loudness of a section that has an ENERGY.

## Technical Context

**Language/Version**: C++20, no Qt

**Primary Dependencies**: none new

**Storage**: none; the song mark `mgl.sound_rules` gets the value `3`

**Testing**: CTest `backlog.r8_366.ac02`, `.ac03`, `.ac04`, `.ac06`, `.ac07`, `.ac08`, `cli.mgl_effects`; the existing tension, cadence, directive, corpus and replay tests

**Target Platform**: Windows x64 first; Linux and macOS as they are

**Project Type**: core library and command line

**Performance Goals**: one compile per direction; a plan of 50 directions in a few seconds

**Constraints**: every existing output byte-identical; sound rules 2 stay the default

**Scale/Scope**: one core file pair, one command, one compile option value, one chord reader shared with the import estimate

## Constitution Check

| Rule | Result |
|---|---|
| Qt-free core | Pass: core only |
| Offline | Pass: no network |
| Old output unchanged | Pass: the report only reads; rules 3 are opt-in; recorded songs are compared by the corpus tests |
| Honest reports | Pass: effects are measured on notes, unknown is said as "not measured" |

Checked again after the design below: no change.

## Project Structure

### Documentation (this feature)

`spec.md`, `plan.md`, `research.md`, `data-model.md`, `quickstart.md`, `contracts/effects.md`, `checklists/`, `tasks.md`

### Source Code (repository root)

```text
include/midigenesis/mgl/direction_effects.h, src/mgl/direction_effects.cpp   the report
include/midigenesis/analysis/import_estimate.h, src/analysis/import_estimate.cpp   the chord that sounds in a span
src/mgl/compiler.cpp, include/midigenesis/mgl/compiler.h, src/mgl/replay.cpp   sound rules 3 and their mark
src/cli/mgl_cli.cpp                  `mgl effects`, `--sound-rules 3`
src/cli/studio/studio_reproduce.cpp  a stored song is replayed with the rules of its mark
tests/core_standalone/direction_effects_check.cpp, tests/cli/mgl_effects.cmake
docs/mgl/README.md
```

**Structure Decision**: one new core file pair; the rest extends existing files.

## Complexity Tracking

None.
