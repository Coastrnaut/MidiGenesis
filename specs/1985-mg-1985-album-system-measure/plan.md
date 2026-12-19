# Implementation Plan: Section-end cadences read in the key in force

**Branch**: `feat/w1-g027-album` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

A new Qt-free reading `mg::analysis::sectionCadences(const Composition&)` labels the closing cadence of every section in
the key in force at the section's last beat (declared key and declared key changes; the notes-only estimate when no
key is declared). Chords come from the frozen theory labeller `mg::theory::labelSpan` (root and quality, read whatever
the key); the cadence rules (FR-003) are applied here to root offsets from the local tonic, so a secondary dominant
(V of V) before a root-position dominant is a half cadence. The frozen MG-753 checkers are not touched. JSON schema
`mg.section_cadence/1`. One test program, test `album.cadence_across_key_change`.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)
**Primary Dependencies**: mg_core only (theory labeller, key estimate, score model)
**Storage**: none
**Testing**: CTest through the `mg_core_tests` runner
**Target Platform**: Windows x64 (record), Linux, macOS
**Project Type**: library function in the music core
**Performance Goals**: one labelSpan call per beat window read; a song of 200 bars well under a second
**Constraints**: Qt-free, deterministic, offline; frozen checkers unchanged
**Scale/Scope**: one header, one source file, one test program

## Constitution Check

| Principle | Status |
|---|---|
| I. Native toolchains | Pass: plain C++ in mg_core |
| II. Local-first, deterministic core | Pass: no network, clock or randomness |
| III. Modular engines | Pass: a new reading beside the frozen checkers; callers opt in |
| IV. MIDI correctness | Pass: reads notes only |
| V. Proportionate verification | Pass: a constructed song with a planted failure, run through CTest |
| VI. Honest quality claims | Pass: a descriptor of harmony, not a quality judgement |
| VII. Provenance and license | Pass: no external data |

No violation. Post-design re-check: unchanged.

## Project Structure

```text
specs/1985-mg-1985-album-system-measure/   spec, plan, research, data-model, quickstart, contracts/section-cadence.md
include/midigenesis/analysis/section_cadence.h
src/analysis/section_cadence.cpp
tests/album/checks/section_cadence_check.cpp   (registered in tests/composer.cmake)
```

**Structure Decision**: the reading sits in src/analysis (music core, picked up by the existing source glob) and is
reused by MG-1420 (boundary labels) without change.
