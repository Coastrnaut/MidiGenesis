# Tasks: The offline composer no longer cuts the first note of a section to a few ticks

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/early-note.md, quickstart.md

**Tests**: first, each with a planted fault that must turn it red. No planted fault is run before the owner's yes.

**Boxes**: ticked only from a reviewer's written report or a test log.

## Phase 1: Setup

- [ ] T001 Register the program `early_note_check` with the cases `rule`, `parts`, `check`, `draft`, `missing`, `provider`, `again` as `core.early_note.<case>` in `tests/workspace/CMakeLists.txt`, and `cli.compose_early_first_note` in `tests/cli/CMakeLists.txt`

## Phase 2: The shared rule (blocks every story)

- [ ] T002 [P] Case `rule` in `tests/core_standalone/early_note_check.cpp`: the five lines of `contracts/early-note.md`, and `HumanizeOptions{}.maxOffsetTicks` and `kOnsetWindowDefault` equal `kMaxEarlyTicks` (FR-007, FR-008) [planted: `>=` for the end after the line]
- [ ] T003 Add `include/midigenesis/core/early_note.h` with `kMaxEarlyTicks` and `startsEarlyFor`
- [ ] T004 [P] Take the default of `maxOffsetTicks` in `include/midigenesis/generators/generators.h` and `kOnsetWindowDefault` in `include/midigenesis/analysis/seam_onset_window.h` from `kMaxEarlyTicks`

## Phase 3: User Story 1 - A section starts with its whole chord (P1)

**Independent test**: `core.early_note.draft`, `cli.compose_early_first_note`

- [ ] T005 [P] [US1] Case `draft`: synthwave A:8,B:8 seed 7 against `gen::composeSong` of the same request: the six early first notes keep start, length, pitch and loudness, the pad's 52 at 15359 lasts 3883 ticks, each is there once, every track has as many notes as before the change (SC-002), no part is missing and no stage has a conflict (AC-1, SC-001) [planted: today's `windowPatch`]
- [ ] T006 [P] [US1] Case `check`: `checkNotePatch` with a reach accepts a note 20 ticks early that sounds past the line; refuses one 21 ticks early, one that ends on the line, and any early note without a reach; the footprint counts the note in the first bar of the scope, not in the bar before (FR-005, FR-006) [planted: every note of the bar before accepted; planted: the note counted in the bar before]
- [ ] T007 [P] [US1] User path in `tests/cli/compose_early_first_note.cmake`: create, compose, export through the real program; `clipped_notes` 5 and the pad's four notes with their lengths (AC-1, AC-2)
- [ ] T008 [US1] `IngestScope::earlyTicks` in `include/midigenesis/orchestration/result_ingestion.h`; span check and footprint in `src/orchestration/result_ingestion.cpp`
- [ ] T009 [US1] `windowPatch` and `windowScope` in `src/orchestration/full_song_workflow.cpp` by the shared rule; comments in `include/midigenesis/orchestration/full_song_workflow.h`

## Phase 4: User Story 2 - A note of section A still ends with section A (P2)

**Independent test**: `core.early_note.parts`

- [ ] T010 [P] [US2] Case `parts` on a small song made by hand: a long note of A is shortened and counted; 21 ticks early stays with A and is shortened; a grace note stays with A; an early note at the end of the song stays; same start and pitch: only B writes, the longer one; an early first note over the end of B is shortened and counted; a part boundary inside a section is as today and its check has no reach; every note is written once (AC-2, FR-002, FR-003) [planted: no note shortened; planted: the early note at the end of the song given to nobody]
- [ ] T011 [US2] `notesOutsideSection` in `src/orchestration/full_song_workflow.cpp` counts an early first note with its own section (FR-011); proven by `core.full_song_standalone` (`notesOutsideSection == 0`)

## Phase 5: User Story 3 - The first note does not depend on the part before (P2)

**Independent test**: `core.early_note.missing`, `core.early_note.provider`

- [ ] T012 [P] [US3] Case `missing`: the pad's section A is refused by its provider; section B still has the four notes whole (AC-3) [planted: the note left to the part of A]
- [ ] T013 [P] [US3] Case `provider`: scripted answers for all parts give the same final hash as the offline run; the early first notes are there once (AC-3)

## Phase 6: User Story 4 - Songs that exist stay as they are (P1)

**Independent test**: `core.early_note.again` and the unchanged tests named in T015

- [ ] T014 [P] [US4] Case `again`: a compose stopped by its time limit, then a whole one in the same song: the final hash equals that of a compose in a new song, and the drafts of the stopped one keep their hashes (FR-010) [planted: the second compose starts from the draft of the first]
- [ ] T015 [US4] Read the diff: no file that reads, exports or replays stored songs is changed (FR-009), no text shown to a person and no request text is new (FR-010, FR-012); `core.engine_that_played.draft_review`, the journeys' `a-reproduce` line and the MG-374 replay tests stay green without a new value (FR-009)

## Phase 7: Golden values and end

- [ ] T016 First run of the new program: compare each changed value with research.md R3; a change that is not in the list is a fault. New values in `tests/core_standalone/engine_that_played_check.cpp`, `tests/core_standalone/compose_route_check.cpp`, `tests/journeys/r6/goldens/cli.txt`, `tests/journeys/r6/goldens/mcp.txt`, `tests/fixtures/mg1127/defaults-identity.json`, `tests/fixtures/pins-manifest.json` (with the reason)
- [ ] T017 Read the bars of T038 (`engine_that_played_check.cpp`, chorale A:3,B:5) from the notes of the new song again
- [ ] T018 Targeted tests: quickstart.md, `core.revision_route_compose`, `fullsong.*`, the journeys, the song outcome tests, the CLI and MCP suites
- [ ] T019 The owner's yes to the changed sound and to running the planted faults; join together with MG-5404

## Dependencies

T001 → T002..T004 → US1. T010..T014 need T009. T016 and T017 need a build. T019 is last.

## Parallel work

T007 is a file of its own. The other cases share one file, so one person writes them.

## Strategy

US1 with the shared rule is the smallest useful step. US2 to US4 prove its edges.
