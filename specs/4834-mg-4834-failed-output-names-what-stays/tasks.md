# Tasks: A failed output names what stays

**Input**: Design documents from `/specs/4834-mg-4834-failed-output-names-what-stays/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/texts.md

## Phase 1: Setup

- [ ] T001 List the writes after a stored change in src/cli/studio/studio_song.cpp and src/cli/studio/studio_chart.cpp

## Phase 2: Foundational

- [ ] T002 Several files in order with the names on a failure in src/cli/studio/studio_core.h and src/cli/studio/studio_core.cpp (FR-005)

## Phase 3: User Story 1 - A song that was made is named when its file fails (P1)

**Goal**: the stored song is found again. **Independent test**: `backlog.mg_4834.failed_output`

- [ ] T003 [US1] Test in tests/cli/studio/song/failed_output_check.cpp (SC-001, SC-003)
- [ ] T004 [US1] Draft, version, approval, copy and next command in src/cli/studio/studio_song.cpp (FR-002, FR-003, FR-004, FR-007, FR-009)

## Phase 4: User Story 2 - A place that can't be written is refused first (P1)

**Goal**: no needless payment. **Independent test**: `backlog.mg_4834.failed_output`

- [ ] T005 [US2] Test in tests/cli/studio/song/failed_output_check.cpp, with a stand-in provider (SC-002)
- [ ] T006 [US2] Check the places before the draft in src/cli/studio/studio_song.cpp (FR-001, FR-008)
- [ ] T007 [US2] The later failure of tests/cli/studio/song/song_flow_check.cpp and tests/cli/studio/song/paid_answer_check.cpp made with one name for both files

## Phase 5: User Story 3 - A calibration names the files already replaced (P2)

**Goal**: no silent mix. **Independent test**: `cli.chart_calibrate` and `backlog.mg_4834.failed_output`

- [ ] T008 [US3] Tests in tests/cli/chart_calibrate.cmake and tests/cli/studio/song/failed_output_check.cpp (SC-002, SC-003)
- [ ] T009 [US3] Places first and one call for the three files in src/cli/studio/studio_chart.cpp (FR-005, FR-006)

## Phase 6: Polish

- [ ] T010 Register the test in tests/core/CMakeLists.txt
- [ ] T011 Build; run the tests of quickstart.md. Logs (C:/GIT/MidiGenesis-tmp/w-4749/logs): test-green454.log, test-join3.log.
- [ ] T012 The planted faults of quickstart.md, each red, then restored (SC-004)
- [ ] T013 Equal places refused, the lost approval and the refused plan value, in src/cli/studio/studio_song.cpp; tests/cli/studio/song/failed_output_check.cpp (the approval: a store that refuses the next save; the plan value: a draft record with a field that this program does not know, because the command line refuses such a field before it starts)

## Dependencies & Execution Order

T001 and T002 first. Story 2 changes the same file as story 1, so it follows it. Story 3 needs only T002. T011 and T012 last.

## Parallel Example

T004 and T009 touch different files.

## Implementation Strategy

Phases 2 to 4 already protect every finished song.
