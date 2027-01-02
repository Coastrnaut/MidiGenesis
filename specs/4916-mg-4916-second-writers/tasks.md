# Tasks: Shared run files keep every line when two programs write

**Input**: Design documents from `specs/4916-mg-4916-second-writers/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/shared-files.md

**Tests**: required, with plants (plan.md, Plants). A task is ticked only after a build and a test log exist.

## Phase 1: Setup

- [ ] T001 Register `core.second_writers` (program `second_writers_check`, own work folder) in `tests/core/CMakeLists.txt`

## Phase 2: Foundational

- [ ] T002 Add the option `addWithoutLock` to `appendRecordLine`: after the wait the line is added without the lock, on a line of its own, in `include/midigenesis/core/record_append.h` and `src/core/record_append.cpp` (FR-006)

## Phase 3: User Story 1 - The log of a batch is complete (P1)

**Goal**: every entry is there, whole. **Independent test**: 8 programs add 100 entries each to one log.

- [ ] T003 [US1] Test in `tests/core_standalone/second_writers_check.cpp`: `events` and `progress`, 8 programs with 100 lines each on a file that ends in a cut-off line, 800 whole lines, normal bytes as before (FR-001 to FR-004, SC-001)
- [ ] T004 [US1] Test in `tests/core_standalone/second_writers_check.cpp`: `stall`, 20 races of two watches, one stall entry (FR-005, SC-002)
- [ ] T005 [US1] Test in `tests/core_standalone/second_writers_check.cpp`: `held`, an entry is in a held log within 4 seconds; a stall entry is left to the next watch (FR-005, FR-006, SC-005)
- [ ] T006 [US1] Test in `tests/core_standalone/factory_interleave_check.cpp`: a progress list that can't be written; the batch goes on and names every missing position (FR-014)
- [ ] T016 [US1] An event log that can't be written stops the batch before the send: MG-4707's test in `tests/core_standalone/factory_drills_check.cpp` stays green with the new way of writing (FR-015, SC-006)
- [ ] T017 [US1] A stall entry in a new log says first that the earlier log is lost (ruling 349), in `src/ai/factory/factory_watch.cpp`; tested in `second_writers_check.cpp` (FR-005)
- [ ] T007 [US1] `appendEvent` with the shared step, and the stall entry checked inside it, in `src/ai/factory/factory_watch.cpp` (FR-001, FR-003 to FR-006)
- [ ] T008 [US1] `appendProgressLine` with the shared step and the sentence for a missing position in `src/ai/factory/factory_interleave.cpp` and `include/midigenesis/ai/factory.h` (FR-002, FR-014)

## Phase 4: User Story 2 - Going back to an earlier selection counts once (P2)

**Goal**: one of two succeeds. **Independent test**: 20 races of two programs from one selection.

- [ ] T009 [US2] Test in `tests/core_standalone/second_writers_check.cpp`: `rollback`, 20 races on an older result folder and 20 on a folder with a revision store; `held`, refused within 8 seconds with unchanged bytes when the selection (both kinds of folder) or the journal is held; with a revision store also the closing line failing after the change (done, one step, no "nothing changed") (FR-007 to FR-009, SC-003, SC-005)
- [ ] T010 [US2] One turn for the check, the journal line and the change in `FolderMonitorSource::rollback`, `src/workspace/experiment_monitor.cpp` (FR-007 to FR-009)

## Phase 5: User Story 3 - Both accounts are kept (P2)

**Goal**: no account is lost. **Independent test**: 6 programs save one account each.

- [ ] T018 [US2] The store's journal wait and `journal_incomplete` in `src/workspace/revision_store.cpp`, the texts in `src/workspace/experiment_monitor.cpp` and `src/gui/experiment_monitor_panel.cpp` (FR-009)
- [ ] T011 [P] [US3] Test in `tests/qt/test_mg4916_key_file_two_writers.cpp`: 10 races of 6 programs, 6 accounts; a held file is refused with `keyfile.busy` and unchanged bytes; made-up keys that are never printed (FR-010 to FR-012, SC-004, SC-005)
- [ ] T012 [P] [US3] One turn for reading, changing and replacing the file in `saveKeyFileAccount`, `src/qt/keyfile.cpp`; the code in the comment of `include/midigenesis/qt/keyfile.h` (FR-010, FR-011)

## Phase 6: Polish

- [ ] T013 The first run of the tests on the older code, before the change: `core.second_writers` and `test_mg4916_key_file_two_writers` red. The plants of plan.md run only with the owner's word (decision 484)
- [ ] T014 Run the tests of `specs/4916-mg-4916-second-writers/quickstart.md`, also those that use the four files today; existing files stay readable and unrepaired (FR-013)
- [ ] T015 Name the product caller of each changed function and list the new sentences of `specs/4916-mg-4916-second-writers/contracts/shared-files.md` for the owner

## Dependencies

T001 and T002 first. The three stories don't need each other: US1 is T003 to T008, US2 is T009 and T010, US3 is T011 and T012. T013 to T015 come last.

## Parallel Example

US3 (T011, T012) uses its own files and can run beside US1 or US2. T009 shares its test file with T003 to T005.

## Implementation Strategy

US1 alone is a useful first result: the log of a batch is complete. US2 and US3 follow in any order.
