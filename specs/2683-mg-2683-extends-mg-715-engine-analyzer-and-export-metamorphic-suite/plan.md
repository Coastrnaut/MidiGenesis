# Implementation Plan: Whole-song key metamorphic suite (MG-2683)

**Branch**: `feat/g-engines-6` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

Add the CTest test `core.r6_mt_song`: a Qt-free program composes every committed song pair (preset, seed, key A, key B)
with the existing song engine, matches tracks by name and records one verdict per track and relation in the MG-715 verdict
table format. Failures need a declared song exemption with a bound that holds; guitar tracks are checked against [40, 76] in
both keys; the row count and six planted faults are checked. No product code changes; generated songs and goldens stay
byte-identical.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang), CMake presets
**Primary Dependencies**: mg_core only (`composeSong`, `mg::Json`), the MG-715 helper `tests/r6/metamorphic/mt_verdicts.h`
**Storage**: committed `tests/r6/metamorphic/song/pairs.json` (input) and `verdicts.json` (record)
**Testing**: CTest `core.r6_mt_song` in the `mg_core_tests` runner (core tests build)
**Target Platform**: Windows x64 of record; Linux and macOS CI
**Project Type**: test suite inside the existing repository
**Performance Goals**: under 60 s for six pairs (12 songs)
**Constraints**: Qt-free, offline, deterministic, synthetic requests only
**Scale/Scope**: 6 pairs, about 30 tracks, about 40 verdict rows

## Constitution Check

- I Native toolchains: CMake test registration only; passes.
- II Offline deterministic core: the program links mg_core only, no network, fixed seeds; passes.
- IV Verified MIDI correctness: strengthens the metamorphic verification; passes.
- V Proportionate verification: one focused test with planted faults; passes.
- VI Honest quality: a failing row is never hidden; an exemption must state its reason and a bound that is checked; passes.
- VII Provenance: synthetic fixtures, no songs or artist names; passes.

Post-design re-check: unchanged, no violations.

## Project Structure

```text
specs/2683-mg-2683-extends-mg-715-engine-analyzer-and-export-metamorphic-suite/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/song-suite.md
└── checklists/requirements.md, metamorphic.md

tests/r6/metamorphic/song/
├── song_check.cpp     # r6_mt_song_check
├── pairs.json         # paired fixtures
└── verdicts.json      # recorded verdict table
tests/core/CMakeLists.txt  # registration next to core.r6_mt_export
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # only if the core filter drops the new test
```

**Structure Decision**: one new folder beside the MG-715 engines, analyzers and export suites; it reuses their verdict
helper unchanged.

## Complexity Tracking

None.
