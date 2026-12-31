# Tasks: Two writers never break a song record

**Input**: Design documents from `specs/4757-mg-4757-song-record-append-lock/`

**Tests**: required, with plants (plan.md, Plants).

**Beside a tick**: "gate 32" is run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4: core.record_append no. 710, core.factory_record no. 713, core.factory_record_v2 no. 677, cli.factory_record no. 3967, core.factory_rebuild no. 717 and core.factory_notes no. 714 Passed. "g34d" is the independent reader's yes in C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 2 (kept as reads-g34d-block2.md, sha256 577f85c8a9), read at cd0451833d. Ticked by hand on 2026-12-30.

## Phase 1: Setup

- [x] T001 (gate 32; g34d) Register `core.record_append` (program `record_append_check`) in `tests/core/CMakeLists.txt`

## Phase 2: Foundational

- [x] T002 (gate 32; g34d) Add `RecordAppendOptions` and the code `factory.record_busy` to `include/midigenesis/orchestration/factory_record.h`
- [x] T003 (gate 32; g34d) Add `platform::saveNew` to `include/midigenesis/core/platform.h` and `src/platform/platform.cpp` (FR-009)

## Phase 3: User Story 1 - Two programs add an entry at the same time (P1)

**Goal**: both entries are kept and the log checks clean. **Independent test**: a second writer between the read and the write.

- [x] T004 (gate 32; g34d) [US1] Test in `tests/core_standalone/record_append_check.cpp`: a second entry from another thread between the read and the write, for the song record and the decision log
- [x] T005 (gate 32; g34d) [US1] Test in `tests/core_standalone/record_append_check.cpp`: two programs add 100 entries each; 200 lines, 0 problems (SC-001); the same folder named in two ways
- [x] T006 (gate 32; g34d) [US1] Test in `tests/core_standalone/record_append_check.cpp`: a header that appears before the new one gets its name stays (FR-009)
- [x] T007 (gate 32; g34d) [US1] Test in `tests/core_standalone/record_append_check.cpp`: the lines of a record with fixed times have the pinned hash of the bytes written before this feature (FR-007, SC-004)
- [x] T008 (gate 32; g34d) [US1] Hold the lock from the read to the write in `appendEvent` and `appendDecision`, `src/orchestration/factory_record.cpp` (FR-001, FR-002, FR-003)
- [x] T009 (gate 32; g34d) [US1] Write the header with `saveNew` in `src/orchestration/factory_record.cpp` (FR-009)

## Phase 4: User Story 2 - A write that fails halfway changes nothing (P1)

**Goal**: the log is as before and the next entry works. **Independent test**: a half write.

- [x] T010 (gate 32; g34d) [US2] Test in `tests/core_standalone/record_append_check.cpp`: half write, full disk and failed flush, with and without an earlier log; a failing cut names the file (FR-005, FR-006, SC-002)
- [x] T011 (gate 32; g34d) [US2] Test in `tests/core_standalone/record_append_check.cpp`: a line of a program without the lock is not cut and gives `factory.record_busy` (FR-004); a broken log is unchanged (FR-008)
- [x] T012 (gate 32; g34d) [US2] Compare the length, append and cut in `src/orchestration/factory_record.cpp` (FR-004, FR-005, FR-006)

## Phase 5: User Story 3 - A record in use is refused clearly (P2)

**Goal**: no hanging program. **Independent test**: a holder that does not let go; a holder that is killed.

- [x] T013 (gate 32; g34d) [US3] Test in `tests/core_standalone/record_append_check.cpp`: a held record gives `factory.record_busy` within the limit and an unchanged log; a killed program's lock is free (FR-002, FR-003, SC-003)

## Phase 6: Polish

- [x] T014 (g34d: both plants red on 2026-12-26, logs in C:/GIT/MidiGenesis-tmp/w-4757/logs and w-4754/logs, and the patches still fit) Plants P1 and P2 in `C:/GIT/MidiGenesis-tmp/w-4757/plants/`: each turns its tests red; logs kept there
- [x] T015 (gate 32; the callers are text: plan.md:53; g34d) Run the tests of `specs/4757-mg-4757-song-record-append-lock/quickstart.md` and the factory tests of the command line; name the product callers (FR-010)

## Dependencies

T001 to T003 first. US1 (T004 to T009) before US2 (T010 to T012), which uses the same write step; US3 (T013) needs T008. T014 and T015 last. One test file, so no task runs in parallel.

## Implementation Strategy

US1 and US2 together are the smallest useful result; US3 only adds the proof of the limit.
