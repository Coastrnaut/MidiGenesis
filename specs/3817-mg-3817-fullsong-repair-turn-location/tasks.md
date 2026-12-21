# Tasks: Full-song repair turn names the failing place

**Input**: Design documents from `specs/3817-mg-3817-fullsong-repair-turn-location/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/repair-turn.md

**Tests**: requested by the ledger (`fullsong.repair_turn_location`). A task is ticked only after it was built and run.

## Phase 1: Setup

- [ ] T001 Register `fullsong.repair_turn_location` (slot `repairTurnLocation`) in tests/qt/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 Let the place function in src/orchestration/result_ingestion.cpp also say whether section, track, bar and beat are all known; `issuePosition` keeps its text (FR-006)
- [ ] T003 Add `WindowPlace`, `formatRepairIssueLines` (sorted, not cut, window's place when the entry's is incomplete) and its hash in include/midigenesis/orchestration/result_ingestion.h and src/orchestration/result_ingestion.cpp (FR-002, FR-003)

## Phase 3: User Story 1 - The next attempt is told where the wrong notes are (P1)

**Goal**: the repair turn names every issue's place, the same bytes in every arm.
**Independent Test**: one window, a scripted wrong answer in each arm, read the request sent.

- [ ] T004 [US1] Write slot `repairTurnLocation` in tests/qt/fs/fsd_same_call.cpp: equal repair turns in P, P+ and T, the exact lines with section, alias, bar and beat, 25 issues give a line each, an answer that is not JSON gets the window's place (SC-001, SC-002)
- [ ] T005 [US1] Keep the issues in `DraftCheck` and pass the lines to `windowRequestText` when the option is on, in include/midigenesis/orchestration/full_song_workflow.h and src/orchestration/full_song_workflow.cpp (FR-004, FR-005)

## Phase 4: User Story 2 - Runs without the setting stay as they were (P1)

**Goal**: off by default, recorded, and a resume with another value is refused.
**Independent Test**: the same window without the option gives the codes-only bytes.

- [ ] T006 [US2] Extend slot `repairTurnLocation` in tests/qt/fs/fsd_same_call.cpp: codes-only bytes without the option and with no, record fields present only when given, wrong value exit 2, resume refused, frozen hash (SC-003)
- [ ] T007 [US2] Add `--repair-turn-location yes|no`, the two record fields and the two resume settings in tests/tools/real_validation.cpp (FR-001, FR-007)
- [ ] T008 [US2] Price the longest repair turn in the dry run in tests/tools/real_validation.cpp and compare both dry runs in slot `repairTurnLocation` (FR-008)

## Phase 5: Polish and proof

- [ ] T009 Build `mg_qt_tests` and `mg_core_tests`, freeze the hash from the program's output, run `^fullsong\.` and `core.full_song_standalone`
- [ ] T010 Planted fault: the turn carries codes only while the option is on; record the failing line in specs/3817-mg-3817-fullsong-repair-turn-location/evidence/planted.md (SC-004)
- [ ] T011 Remove the plant, rebuild and rerun; run `mg_ledger validate`

## Dependencies

T001 to T003 come first. T005 needs T003; T007 needs T005; T008 needs T007. T009 needs all code, T010 needs T009, T011 needs T010.
Nothing is marked [P]: the tests share one file and the code shares the window loop.

## Implementation Strategy

US1 is the smallest useful step; US2 must be in the same change, because the default has to stay unchanged.
