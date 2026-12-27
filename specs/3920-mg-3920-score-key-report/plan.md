# Implementation Plan: Score export keeps or reports every key change (MG-3920)

**Branch**: `feat/r7-g093-export` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3920-mg-3920-score-key-report/spec.md`; parent plan section a of
`specs/2119-mg-2119-exported-midi-or-package-system-persist-part-2-of-2/plan.md`.

## Summary

The score export (toMusicXml, src/export/package.cpp) writes a key at a bar only when its signature differs from the bar before,
and keyAtBarOf keeps only the last change of a bar. One new loop after the existing "after the last measure" key loop adds report
items for the two silent cases. No score byte changes.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja presets)
**Primary Dependencies**: mg_core only (Qt-free)
**Storage**: N/A
**Testing**: one mg_core_tests program, `musicxml_keeps_or_reports_check`, registered as
`backlog.cap_0502.ac01_musicxml_keeps_tempo_key_or_reports`
**Target Platform**: Windows x64 of record; Linux and macOS build the same core
**Project Type**: desktop app with a Qt-free core library
**Performance Goals**: the loop is O(k²) in the number of key changes of a song (tens at most)
**Constraints**: score bytes unchanged; existing score pins (musicxml_fidelity_check) unchanged
**Scale/Scope**: about 20 lines of product code and one test

## Constitution Check

- I Native toolchains: MSVC/CMake only. Pass.
- II Offline deterministic core: mg_core, no Qt or network; the items are deterministic. Pass.
- IV Verified MIDI correctness: MIDI bytes untouched; the score keeps its bytes. Pass.
- V Proportionate verification: one targeted test with a planted fault. Pass.
- VI Honest quality: the report names what the score cannot show instead of hiding it. Pass.
- VII Provenance and licence: no new data. Pass.

Re-checked after design: no change.

## Project Structure

### Documentation (this feature)

```text
specs/3920-mg-3920-score-key-report/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/report-items.md
└── tasks.md
```

### Source Code (repository root)

```text
src/export/package.cpp                                  # toMusicXml: new report loop
tests/core_standalone/musicxml_keeps_or_reports_check.cpp  # new test program
tests/core/CMakeLists.txt                               # registration
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # row if the gate core filter drops the test
```

**Structure Decision**: the existing export module and the core test runner; no new library.

## Complexity Tracking

None.
