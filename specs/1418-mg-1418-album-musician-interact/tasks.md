# Tasks: Intended seams, a transitions switch and a user order profile for the album

**Input**: Design documents from `specs/1418-mg-1418-album-musician-interact/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/relation-plan-intended.md, quickstart.md

**Tests**: written and compiled, never run (owner 2026-12-12); test tasks end at "compiles". T012 is the deferred run.

## Phase 1: Setup

- [ ] T001 Confirm the lane files: `include/midigenesis/arrange/song_from_source.h`, `src/arrange/song_from_source.cpp`, `include/midigenesis/composer/autonomous_album_plan.h`, `src/composer/autonomous_album_plan.cpp`, `tests/song_from_source.cmake`, `tests/composer.cmake`

## Phase 2: User Story 1 - Transitions switch (P1) MVP

**Goal**: AC-2. **Independent test**: `core.arrangement.transitions_toggle`.

- [ ] T002 [US1] Add `bool transitions = true;` to `SongFromSourceRequest` in `include/midigenesis/arrange/song_from_source.h` (default keeps every output byte-identical, FR-001)
- [ ] T003 [US1] In `src/arrange/song_from_source.cpp` `songFromSource()`: when `!req.transitions`, skip the transitions step and add one report note per planned join, "section <label>: <kind> left out (transitions off)", in section order (FR-002, FR-003)
- [ ] T004 [US1] In `src/arrange/song_from_source.cpp` `diagnoseArrangement()`: when `!req.transitions`, use no transition windows (FR-003)
- [ ] T005 [P] [US1] Write `tests/core_standalone/transitions_toggle_check.cpp` (quickstart scenarios 1-5, MG-1066 hand source with one fill and one pickup; planted failure: another seed) and register `core.arrangement.transitions_toggle` in `tests/song_from_source.cmake`; compiles

## Phase 3: User Story 2 - Intended seam mark (P2)

**Goal**: AC-1, this lane's part. **Independent test**: `core.album_relation_plan_intended`.

- [ ] T006 [US2] Add `bool intended = false;` to `album::PairRelation` in `include/midigenesis/composer/autonomous_album_plan.h` (FR-004)
- [ ] T007 [US2] In `src/composer/autonomous_album_plan.cpp`: accept `intended` in `parseRelationPlan()` (boolean only, else `ws.album.relations.schema` "<pair>: 'intended' must be true or false"), write it in `relationPlanToJson()` only when true; no change to `validateRelationPlan()` (FR-004, FR-005)
- [ ] T008 [P] [US2] Write `tests/album/checks/relation_plan_intended_check.cpp` (quickstart scenarios 1-4) and register `core.album_relation_plan_intended` in `tests/composer.cmake`; compiles

## Phase 4: Requests and polish

- [ ] T009 Post the requests in docs/lab/macos.md "Music lane: needs from other lanes": relations report label (FR-006), user order profile for `studio album sequence` and `cli.studio.album_sequence_user_profile` (FR-007), audit rows
- [ ] T010 Build both macOS trees with warnings as errors (`macos-appleclang`, `macos-appleclang-core`)
- [ ] T011 Read the whole diff of the feature before the report
- [ ] T012 Deferred to the owner's final test run: run `core.arrangement.transitions_toggle` and `core.album_relation_plan_intended`; until then "written, not run"

## Dependencies

- T002 before T003, T004, T005; T006 before T007, T008. US1 and US2 are independent (different files).
- T010 after T002-T008; T011 after T010.

## Parallel examples

- T005 and T008 (different test files) can be written together once T002 and T006 are in.

## Implementation strategy

MVP is US1 (AC-2, fully in lane). US2 adds the plan field the requested report label reads.
