# Implementation Plan: Intended seams, a transitions switch and a user order profile for the album

**Branch**: `platform/macos-arm64` (macOS music lane) | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1418-mg-1418-album-musician-interact/spec.md`

## Summary

AC-2: `SongFromSourceRequest` gets `bool transitions = true`. When false, `songFromSource()` skips its transitions
step (fills into Drums, pickups into the Transitions track) and reports each planned join it left out;
`diagnoseArrangement()` then treats no join as a transition window. Every other step is untouched, so the result
equals the plan with every join set to "none".
AC-1 (this lane's part): `album::PairRelation` gets `bool intended = false`; `parseRelationPlan()` accepts an optional
boolean `intended` per pair and `relationPlanToJson()` writes it only when true. The relations report label (analysis
lane) and the user order profile of `studio album sequence` (AC-3, analysis and CLI lanes) were first written as requests and are part of the
feature now (tasks T013-T016).

## Technical Context

**Language/Version**: C++20 (MSVC of record; AppleClang and GCC/Clang for the platform builds)

**Primary Dependencies**: `mg_core` only; no Qt, no network

**Storage**: the album relation plan file (`mg.album.relations/1`), read and written by existing functions

**Testing**: `transitions_toggle_check` (CTest `core.arrangement.transitions_toggle`, registered in
`tests/song_from_source.cmake`) and `relation_plan_intended_check` (CTest `core.album_relation_plan_intended`,
registered in `tests/composer.cmake`); plus `cli.song_from_source` and `cli.studio.album_sequence_user_profile`

**Target Platform**: every preset, including the Qt-free core presets

**Project Type**: library changes in the Qt-free core

**Performance Goals**: none new (the switch only skips work)

**Constraints**: default outputs byte-identical (songs, relation plan files, MG-756 seam values, seam table); deterministic

**Scale/Scope**: songs up to 512 bars, albums of tens of songs

## Constitution Check

| Principle | Status |
|---|---|
| I. Native toolchains | Pass: plain C++ in mg_core |
| II. Local-first, deterministic core | Pass: no provider, network or clock; the switch removes a step, it adds no randomness |
| III. Modular engines | Pass: an opt-out flag on one engine step; a new optional plan field |
| IV. MIDI correctness | Pass: the off-song is the existing all-"none" song; validation unchanged |
| V. Test-first, evidence-backed | Pass: core and command tests; the fail check is in quickstart.md |
| VI. Honest quality claims | Pass: the mark is described as the plan's statement, not a quality verdict |
| VII. Provenance and license | Pass: no external data |

No unjustified violation. Post-design re-check: unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/1418-mg-1418-album-musician-interact/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/relation-plan-intended.md
├── checklists/requirements.md
└── tasks.md            (from /speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/arrange/song_from_source.h        SongFromSourceRequest::transitions
src/arrange/song_from_source.cpp                      skip the transitions step; report; diagnosis windows
include/midigenesis/composer/autonomous_album_plan.h  PairRelation::intended
src/composer/autonomous_album_plan.cpp                parse and write `intended`
tests/core_standalone/transitions_toggle_check.cpp    AC-2 test
tests/song_from_source.cmake                          registers core.arrangement.transitions_toggle
tests/album/checks/relation_plan_intended_check.cpp   AC-1 plan-field test
tests/composer.cmake                                  registers core.album_relation_plan_intended
```

**Structure Decision**: change the two existing units that own the transitions step and the relation plan; no new unit.

## Wiring (first written as requests; done in T013-T016)

- Analysis lane (`src/analysis/album/album_relations.cpp`): put `intended` (from `PairRelation::intended`) beside each
  measured seam in the relations report, with the note "describes the plan, not the connection quality"; seam values
  and `studio lab seam-table` unchanged (FR-006).
- Analysis and CLI lanes (`src/analysis/album/album_sequence.cpp`, `src/cli/studio/studio_album_sequence.cpp`): a user
  order profile file for `studio album sequence`, the ranking under it, and the test
  `cli.studio.album_sequence_user_profile` (FR-007).
- Lead: test-audit and dispositions rows for the two new core tests.
