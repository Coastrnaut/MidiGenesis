# Implementation Plan: MG-2071 Trap and lo-fi drum idioms

**Branch**: `feat/w1-misc-eval` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/2071-mg-2071-evaluation-rhythm-system-create/spec.md`

## Summary

Two preset-specific drum steps in the song compose pipeline (`src/generators/song.cpp`), placed after the groove and
humanization loop and the MG-2024 shared-section copy (so a copied section never carries a roll into a song end), and
before lyrics, channels and the final-chorus lift: (1) trap: a closed hi-hat 32nd-note roll in the last beat of every
section followed by another section; (2) lo-fi hip-hop: the beat-2 snare moved late by a 32nd of a beat. The lo-fi swing
is already 13:11 (swing_16th at 0.25) and is pinned by a test. The song metadata records `drum_idioms = mg-2071-v1` and
the report gains one note. Shared drum engines (`rhythm_arrangement.cpp`) are not changed.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core only (Qt-free)
**Storage**: N/A
**Testing**: CTest; a new `mg_core_tests` program `drum_idioms_check` (tests/generators) with three cases ac1, ac2, ac3
**Target Platform**: Windows x64 of record; Linux/macOS dev builds
**Project Type**: library + CLI
**Performance Goals**: negligible (one pass over the drum notes)
**Constraints**: every other preset byte-identical (cli.presets_unchanged_mg3743 hashes for 55 presets unchanged)
**Scale/Scope**: two functions of about 40 lines, one test file, two band rows, two hash lines

## Constitution Check

- I Native toolchains: C++/CMake only. PASS
- II Local-first, deterministic core: the steps are deterministic, take no random draws, live in mg_core (no Qt). PASS
- III Modular engines: shared drum engines untouched; preset-scoped steps. PASS
- IV Verified MIDI correctness: roll notes are clamped inside the beat; notes stay sorted; hard gate still runs in core.genre_presets. PASS
- V Proportionate verification: feature tests plus the preset band check and the preset hash golden. PASS
- VI Honest quality: the steps implement named idioms; no quality claim; bands re-measured with the calibrate writer. PASS
- VII Provenance: no copied music; general genre traits only. PASS
- Historical fixture hashes: the two preset hash lines change explicitly, with the version note (Principle: preserve or version explicitly). PASS

## Project Structure

```text
src/generators/song.cpp                         # the two steps + metadata/report note
src/generators/genre_profiles.cpp               # trap and lofi_hiphop band rows re-measured (if they move)
tests/core_standalone/drum_idioms_check.cpp          # new: ac1 ac2 ac3
tests/generators/CMakeLists.txt                 # registers backlog.cap_0477a.* tests
tests/cli/expected/presets_unchanged_mg3743/hashes.txt  # two lines re-recorded
tests/cli/presets_unchanged.cmake               # header note naming the MG-2071 version change
```

**Structure Decision**: single project; changes in the generators module and its tests.

## Complexity Tracking

None.
