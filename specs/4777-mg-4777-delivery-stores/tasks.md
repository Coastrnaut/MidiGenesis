# Tasks: No song is lost from the catalogue when deliveries overlap or stop

**Input**: Design documents from `specs/4777-mg-4777-delivery-stores/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/factory-deliver.md, quickstart.md

**Tests**: asked for in the task; each story has its tests first.

## Phase 1: Setup

- [ ] T001 Build on MG-4774: `recordLockName` in `include/midigenesis/core/record_append.h` is on the branch

## Phase 2: Foundational

- [ ] T002 `withStoreLock`, `addPrint` and `addIndexRow` in `src/orchestration/factory_post.cpp`: lock, read, check, add, save; `write` false only checks (FR-001, FR-002, FR-007)
- [ ] T003 `prepareEntries` and `recordDelivered` in `src/orchestration/factory_post.cpp`, used by a first and a repeated delivery (FR-009, FR-010)

## Phase 3: User Story 1 - Deliveries that overlap keep every song (P1)

**Goal**: no entry of another delivery is lost. **Independent test**: four deliveries at the same time.

- [ ] T004 [US1] Test: four deliveries at once give four rows and four prints, in `tests/cli/factory_deliver.cmake` (SC-001)
- [ ] T013 [US1] Test: another program holds the index or the print store: exit 3, `factory.busy`, unchanged index and album, for a first and a repeated delivery, in `tests/cli/factory_deliver.cmake`; `child hold` of `tests/core_standalone/shared_log_check.cpp` ends when told (SC-005, FR-007)
- [ ] T005 [US1] `deliverSong` checks both stores before the album and adds to each after it, in `src/orchestration/factory_post.cpp` (FR-003, FR-004)

## Phase 4: User Story 2 - Delivering again finishes a delivery that stopped (P1)

**Goal**: "unchanged" hides nothing. **Independent test**: take away print, row and event, deliver again, compare the bytes.

- [ ] T006 [US2] Test: all three put back with the same bytes, a further delivery adds nothing, only the row missing, a damaged store, a damaged index, two albums where one name ends the other, in `tests/cli/factory_deliver.cmake` (SC-002, SC-003, FR-005 to FR-009)
- [ ] T007 [US2] The "same MIDI" branch of `deliverSong` in `src/orchestration/factory_post.cpp`: a print when "the number is missing", a row when "no row has exactly this path in the path column", the event when there is "no such event for this attempt, and a delivery record names the attempt and the MIDI" (FR-005, FR-007, FR-008)
- [ ] T008 [US2] `DeliverResult::putBack` in `include/midigenesis/orchestration/factory_post.h` and the answer in `src/cli/factory_post_cli.cpp` (FR-006)
- [ ] T014 [US2] Finish a later version that has no delivery record, in `src/orchestration/factory_post.cpp`; test "stopped version 2" in `tests/cli/factory_deliver.cmake` (FR-011)

## Phase 5: Polish and proof

- [ ] T009 Build and run the test of quickstart.md; the older expectations of `tests/cli/factory_deliver.cmake` are unchanged (SC-004); name the logs in the report
- [ ] T010 Run the plants P1 to P5 of plan.md; the test must turn red at the named place
- [ ] T011 Read `withStoreLock` in `src/orchestration/factory_post.cpp`: the wait ends after 10 s with `factory.busy`, and no lock is taken inside another (FR-002)
- [ ] T012 List the new wording of research.md R5 for the owner in the report

## Dependencies

T001, T002, T003, then the stories. Both stories change the same two files, so they run one after the other. Phase 5 comes last.

## Parallel example

None: one source file and one test file.

## Implementation strategy

US1 ends the silent loss when deliveries overlap. US2 repairs what a stop left out.
