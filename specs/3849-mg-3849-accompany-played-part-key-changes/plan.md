# Implementation Plan: Accompaniment of a played part follows key changes

**Branch**: `feat/g-findings-2` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3849-mg-3849-accompany-played-part-key-changes/spec.md`

## Summary

`accompanyPlayedPart` (MG-1535) picks the key sounding at the first played bar and harmonizes the whole part in it. The
harmonize command (MG-3828) already splits a melody's bars into key stretches (`keyStretches`) and harmonizes each in its
own key (`harmonizeStretches`, which returns exactly `harmonizeMelody`'s result for one stretch). The accompaniment uses
the same two functions, so a single-key part is byte-identical by construction, and the report gains the stretches used.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: mg_core only (generators/harmonize); no Qt, no network

**Storage**: N/A (in-memory Composition result)

**Testing**: one new Qt-free check program in mg_core_tests, CTest `core.harmony.accompany_key_change`; the existing
`backlog.cap_0180.ac01_accompaniment_follows_played_tempo` must keep passing unchanged

**Target Platform**: Windows x64 (record), Linux, macOS

**Project Type**: library (core generator)

**Performance Goals**: same cost as before (one harmonizer pass per stretch)

**Constraints**: deterministic; Qt-free; single-key output byte-identical

**Scale/Scope**: one function, one report field, one test program

## Constitution Check

- I Native toolchains: C++/CMake only. PASS.
- II Offline deterministic core: core-only change, deterministic, no network. PASS.
- III Modular engines: reuses the existing key-stretch harmonizer; no new engine. PASS.
- IV Verified MIDI correctness: chord tones per stretch checked against the scale; planted single-key reading caught. PASS.
- V Proportionate verification: one targeted check plus the existing MG-1535 check. PASS.
- VI Honest claims: no quality claim; the report states the keys used. PASS.
- VII Provenance/licence: no external material. PASS.

Re-check after design: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3849-mg-3849-accompany-played-part-key-changes/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/accompany-keys.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/generators/harmonize.h   # AccompanyReport gains `keys`; comment updated
src/generators/harmonize.cpp                 # accompanyPlayedPart uses keyStretches + harmonizeStretches
tests/core_standalone/accompany_key_change_check.cpp   # new check
tests/generators/CMakeLists.txt              # registers core.harmony.accompany_key_change
```

**Structure Decision**: core library change plus one standalone check, beside the MG-1535 and MG-3828 checks.

## Complexity Tracking

None.
