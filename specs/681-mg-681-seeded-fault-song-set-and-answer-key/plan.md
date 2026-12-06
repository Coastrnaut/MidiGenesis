# Implementation Plan: Seeded-fault song set and answer key

**Branch**: `feat/mg-669-originality-screen` (group branch) | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/681-mg-681-seeded-fault-song-set-and-answer-key/spec.md`

## Summary

Add five seeded fault classes to the R6-018 planting library (MG-675, `mg::analysis`, Qt-free) as a second entry point
beside `plantTransform`: `plantFault(input, {songId, class, seed})` returns the fault song and a
`midigenesis.r6.fault_labels.v1` label, and `verifyFault(input, output, label)` rebuilds the expected song from the
label alone and checks the class relation. A C++ test tool compiles the 24 frozen R6-004 songs exactly as MG-675 does,
plants 24 x 5 faults with frozen seeds, and compares the regenerated answer key and manifest byte for byte with the
committed files in `tests/r6/faults/`; it also round-trips every fault song through a Standard MIDI File, measures exact
recurrence (MG-671) before and after for the recurrence class, and runs the tampering cases. CTest:
`governance.r6_fault_set_manifest`.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core only (analysis, midi, mgl, evolution for the recurrence measure in the test tool)
**Storage**: committed JSON and Markdown under `tests/r6/faults/`; fault songs are regenerated, not committed
**Testing**: CTest `governance.r6_fault_set_manifest` (standalone program in `mg_core_tests`)
**Target Platform**: Windows x64 (portable code; no OS calls)
**Project Type**: library + test tool
**Performance Goals**: the whole check runs in a few seconds (120 plantings, 24 compiles)
**Constraints**: Qt-free, offline, integer arithmetic and the portable RandomStream only, byte-stable output
**Scale/Scope**: 24 songs x 5 classes = 120 pairs

## Constitution Check

- Qt-free core: the new code lives in `src/analysis` (mg_core); no Qt include. PASS
- Offline default: no network code, 0 USD. PASS
- No Python tooling: generator and check are C++ (the prompt's `python -I` script is replaced; lead decision). PASS
- Locks respected: locked tracks, notes and sections are never edited; a pair with only locked material is refused. PASS
- No copied music: the inputs are the project's own frozen R6-004 fixture songs. PASS
- Historical fixtures preserved: MG-675's code paths, labels and golden files are unchanged (additions only). PASS

## Project Structure

### Documentation (this feature)

```text
specs/681-mg-681-seeded-fault-song-set-and-answer-key/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/fault-labels.md
└── checklists/ (requirements.md, research-only.md)
```

### Source Code (repository root)

```text
include/midigenesis/analysis/fault_suite.h     # new: plantFault, verifyFault, fault class names
src/analysis/fault_suite.cpp                    # new: the five classes and the verifier
tests/core_standalone/r6_fault_set_check.cpp    # new: regenerate, compare, verify, round-trip, tamper
tests/core/CMakeLists.txt                       # register governance.r6_fault_set_manifest
tests/r6/faults/README.md                       # frozen class definitions (before any consumer)
tests/r6/faults/answer-key.json                 # generated with --write, then compared byte for byte
tests/r6/faults/manifest.json                   # generated with --write, then compared byte for byte
```

**Structure Decision**: one new header/source pair in the analysis module next to `transform_suite.*`, sharing its
conventions (`compositionSha256`, 1-based bars, label hashes) but not its internals. The recurrence measure is called
from the test tool, not from the library, so `analysis` does not depend on `evolution`.

## Known issues / decisions

- The recurrence ceiling for a fault is the original song's exact recurrence (MG-671 measure); a fault entry records
  `before`, `after` and `ceiling` and the check requires `after > ceiling`. These values are added to the entry by the
  test tool (the library stays independent of `evolution`).
- `broken_section_count` and `tempo_drift` are song-level faults: their `track` is null and `track_id` is -1.
- Measured (generator version 1): wrong_chord_tone, register_collision, broken_section_count and tempo_drift plant on
  all 24 songs; recurrence_over_ceiling plants on 11 and refuses 13 (`fault.no_melody_bar`): these songs already
  repeat their themes, so overwriting 3 bars removes as many recurring windows as the copies add. SC-001 holds (4 of 5
  classes with >= 20 faults). 537 tampering cases are reported.
- To keep `analysis` independent of `evolution`, `FaultRequest.accept` (optional) lets the caller accept a candidate;
  recurrence_over_ceiling tries its eligible bars in seeded order and takes the first accepted copy. The test tool
  passes "exact recurrence rises" (README class 5). Reversible lead decision.
