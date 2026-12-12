# Implementation Plan: Eight-bar source to song

**Branch**: `round8/mg-1063-1067-rhythm` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

A song-from-source composer in the arrangement module: validate the 8-bar source and section list, build the time
map and the tiled chord list, copy source tracks per section (protected copies for locked tracks), generate the
preset roles that the source lacks per section with the song engine's role runner (shared, not duplicated), place
local transitions, assign channels and ids. A diagnosis returns MG-1054 findings, and a comparison runs three arms on
one brief without choosing a winner. The song engine's role runner steps move into three small shared functions with
byte-identical behaviour (guarded by the MG-1063 parity pins and the existing golden tests).

## Technical Context

**Language/Version**: C++20 (MSVC record; GCC/Clang dev)
**Primary Dependencies**: mg_core generators (song engine presets, registry, runWithFallback, generateTransition,
orchestration lanes), core (Composition, TimeMap, assignChannels, validateComposition, sha256), analysis findings
**Storage**: N/A
**Testing**: `song_from_source_check` (`core.song_from_source`), independent per-bar tick table; `core.rhythm_guide`
parity pins and coordinated cases; song/engine/golden area tests
**Target Platform**: Windows x64 record; Linux/macOS dev
**Project Type**: library
**Performance Goals**: a 64-bar song in well under a second on the record machine
**Constraints**: Qt-free, deterministic, no network/provider/file I/O, song engine bytes unchanged
**Scale/Scope**: 1 header + 1 source in arrange; 3 shared runner functions in song.h/.cpp; 1 test + cmake fragment

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| I Native toolchains | Plain C++20 | PASS |
| II Offline deterministic core | Seeded substreams; no I/O | PASS |
| III Modular engines | Reuses registry, runner and transition generator | PASS |
| IV Verified MIDI correctness | Exact bar total, independent tick table, validateComposition | PASS |
| V Test-first evidence | Hand source + planted faults first | PASS |
| VI Honest quality | No winner, no listening claim, uncertainty note | PASS |
| VII Provenance | Original rules; no copied music | PASS |

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/generators/song.h          # + RoleLane, roleLane, roleSectionInput, scaleSectionVelocity
src/generators/song.cpp                        # composeSong uses them (same order of operations)
include/midigenesis/arrange/song_from_source.h # request, report, songFromSource, repeatOnly, diagnoseArrangement, compareArms
src/arrange/song_from_source.cpp
tests/core_standalone/song_from_source_check.cpp, tests/song_from_source.cmake
```

**Structure Decision**: the plan entry's files; the shared runner lives with the song engine so there is one composer.

## Complexity Tracking

Estimate about 4 h (over the 3 h line): split note: (a) shared runner + composer + protected copy + dropout (US1, US2),
(b) transitions, diagnosis and comparison (US3, US4). Both on this branch; no new ids (brief).
