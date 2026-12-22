# Tasks: Album cue sheet and transitions proof (MG-3107)

**Input**: plan.md, spec.md, data-model.md, contracts/cue-cumulative-check.md
**Tests**: this feature is a test (FR-001..FR-008).

## Phase 1: Setup

- [X] T001 Add mode `cues` and its usage line to tests/cli/studio/album_g146/album_g146_check.cpp, reusing writeSongs, writeAlbum, makeAlbum and albumHead (three songs t1, t2, t3)

## Phase 2: Foundational

- [X] T002 Add the independent length (latest note end through the song's own time map, exact microseconds, rounded half up to the millisecond) and the validator `cueDefects(sheet JSON, csv text, lengths, ids, previews)` returning a defect list, in tests/cli/studio/album_g146/album_g146_check.cpp

## Phase 3: User Story 1 - Cue sheet start times add up (P1)

**Independent test**: `cli.studio.album_cue_cumulative`.

- [X] T003 [US1] Write `album cue-sheet --out DIR --gap 0`; validator accepts: 3 rows in album order, start(k) == sum of lengths before k in ms, length(k) == independent length, total == sum, CSV has 3 song lines
- [X] T004 [US1] Planted: a copy with row 2's start shifted by 1 ms and a copy with rows 1 and 2 swapped are both rejected

## Phase 4: User Story 2 - Two transition previews (P2)

- [X] T005 [US2] Write `album transition --from 1 --wav` and `--from 2 --wav` into DIR; validator accepts exactly transition-01-02 and transition-02-03, each with .json, .mid and .wav (RIFF/WAVE header), from/to ids and positions right, notes > 0 on both sides; `--from 3` refused with studio.usage.from
- [X] T006 [US2] Planted: the preview set without transition-02-03 is rejected
- [X] T007 [US2] Second run into another folder: cue sheet and preview files byte-identical; album head unchanged

## Phase 5: Polish

- [X] T008 Register `cues:album_cue_cumulative` in the G146 foreach in tests/core/CMakeLists.txt and add the dropped row to tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [X] T009 Build mg_core_tests through the token and run the targeted tests

## Dependencies

T001 -> T002 -> T003 -> T004; T002 -> T005 -> T006 -> T007; T008, T009 last.
