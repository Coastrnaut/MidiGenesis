# Implementation Plan: MG-2830 P001 D-minor F# share with its denominator and instruments

**Branch**: `feat/r7-g046-mgl` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2830-mg-2830-additions-mg-1108-pcps/spec.md`

## Summary

`keyReportJson` (MG-889, src/evolution/lab_commands.cpp) already builds the duration-weighted pitch-class histogram of the
pitched tracks. It gains two fields computed in the same loop: `denominator` (basis sentence, total ticks, excluded
track names) and `tracks` (per pitched track: name, role, program, ticks, pc_ticks). A committed joined fixture pins
P001 seed 2026 on arms A1 and A2, and a new CLI test checks the report against it, the sum identities and the F# bound.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core (evolution lab commands, Qt-free); `midigenesis_ws studio lab arm`

**Storage**: committed fixture JSON under tests/fixtures/lab/

**Testing**: CTest `cmake -P` script with `string(JSON)`

**Target Platform**: Windows x64 of record; Linux/macOS dev

**Project Type**: CLI + core library

**Performance Goals**: one extra pass is not needed (same loop); negligible

**Constraints**: opt-in field only; default output, songs, MIDI hashes, goldens unchanged; no generator change

**Scale/Scope**: one function, one fixture, one test

## Constitution Check

- I Native toolchains: C++/CMake only. PASS
- II Offline deterministic core: core stays Qt-free and offline; integer ticks keep output deterministic. PASS
- III Modular engines: no engine change. PASS
- IV Verified MIDI: MIDI hashes asserted unchanged by the existing tests (cli.r6_lab_arm_key_report compares SMF hash with and without the option). PASS
- V Proportionate verification: one targeted test with two planted faults. PASS
- VI Honest quality: the bound is a measured share, no listening claim. PASS
- VII Provenance: the prompt text is read from tuning.json by id, not copied. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2830-mg-2830-additions-mg-1108-pcps/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/key-report-denominator.md
└── tasks.md
```

### Source Code (repository root)

```text
src/evolution/lab_commands.cpp                     # keyReportJson: denominator + tracks
tests/fixtures/lab/mg2830-p001-key-report.json     # joined fixture (new)
tests/cli/studio/lab/mg2830_p001_fsharp_joined.cmake  # new test script
tests/cli/CMakeLists.txt                           # cli.mg2830_p001_fsharp_joined registration
```

**Structure Decision**: extend the existing opt-in report; no new command or schema id.

## Complexity Tracking

None.
