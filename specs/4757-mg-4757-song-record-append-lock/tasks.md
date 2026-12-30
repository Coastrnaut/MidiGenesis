# Tasks: Two writers never break a song record

**Input**: Design documents from `specs/4757-mg-4757-song-record-append-lock/`

**Tests**: required, with plants (plan.md, Plants).

## Phase 1: Setup

- [ ] T001 Register `core.record_append` (program `record_append_check`) in `tests/core/CMakeLists.txt`

## Phase 2: Foundational

- [ ] T002 Add `RecordAppendOptions` and the code `factory.record_busy` to `include/midigenesis/orchestration/factory_record.h`
- [ ] T003 Add `platform::saveNew` to `include/midigenesis/core/platform.h` and `src/platform/platform.cpp` (FR-009)

## Phase 3: User Story 1 - Two programs add an entry at the same time (P1)

**Goal**: both entries are kept and the log checks clean. **Independent test**: a second writer between the read and the write.

- [ ] T004 [US1] Test in `tests/core_standalone/record_append_check.cpp`: a second entry from another thread between the read and the write, for the song record and the decision log
- [ ] T005 [US1] Test in `tests/core_standalone/record_append_check.cpp`: two programs add 100 entries each; 200 lines, 0 problems (SC-001); the same folder named in two ways
- [ ] T006 [US1] Test in `tests/core_standalone/record_append_check.cpp`: a header that appears before the new one gets its name stays (FR-009)
- [ ] T007 [US1] Test in `tests/core_standalone/record_append_check.cpp`: the lines of a record with fixed times have the pinned hash of the bytes written before this feature (FR-007, SC-004)
- [ ] T008 [US1] Hold the lock from the read to the write in `appendEvent` and `appendDecision`, `src/orchestration/factory_record.cpp` (FR-001, FR-002, FR-003)
- [ ] T009 [US1] Write the header with `saveNew` in `src/orchestration/factory_record.cpp` (FR-009)

## Phase 4: User Story 2 - A write that fails halfway changes nothing (P1)

**Goal**: the log is as before and the next entry works. **Independent test**: a half write.

- [ ] T010 [US2] Test in `tests/core_standalone/record_append_check.cpp`: half write, full disk and failed flush, with and without an earlier log; a failing cut names the file (FR-005, FR-006, SC-002)
- [ ] T011 [US2] Test in `tests/core_standalone/record_append_check.cpp`: a line of a program without the lock is not cut and gives `factory.record_busy` (FR-004); a broken log is unchanged (FR-008)
- [ ] T012 [US2] Compare the length, append and cut in `src/orchestration/factory_record.cpp` (FR-004, FR-005, FR-006)

## Phase 5: User Story 3 - A record in use is refused clearly (P2)

**Goal**: no hanging program. **Independent test**: a holder that does not let go; a holder that is killed.

- [ ] T013 [US3] Test in `tests/core_standalone/record_append_check.cpp`: a held record gives `factory.record_busy` within the limit and an unchanged log; a killed program's lock is free (FR-002, FR-003, SC-003)

## Phase 6: Polish

- [ ] T014 Plants P1 and P2 in `C:/GIT/MidiGenesis-tmp/w-4757/plants/`: each turns its tests red; logs kept there
- [ ] T015 Run the tests of `specs/4757-mg-4757-song-record-append-lock/quickstart.md` and the factory tests of the command line; name the product callers (FR-010)

## Dependencies

T001 to T003 first. US1 (T004 to T009) before US2 (T010 to T012), which uses the same write step; US3 (T013) needs T008. T014 and T015 last. One test file, so no task runs in parallel.

## Implementation Strategy

US1 and US2 together are the smallest useful result; US3 only adds the proof of the limit.
